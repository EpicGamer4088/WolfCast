#include "backend.h"
#include <QCoreApplication>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QGuiApplication>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QNetworkInterface>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QPalette>

namespace {

bool isGnomeDesktop() {
    return qEnvironmentVariable("XDG_CURRENT_DESKTOP").contains("GNOME", Qt::CaseInsensitive);
}

QString gnomeAccent() {
    if (!isGnomeDesktop()) return {};
    const QString gsettings = QStandardPaths::findExecutable("gsettings");
    if (gsettings.isEmpty()) return {};

    QProcess process;
    process.start(gsettings, {"get", "org.gnome.desktop.interface", "accent-color"});
    if (!process.waitForFinished(1000) || process.exitStatus() != QProcess::NormalExit ||
        process.exitCode() != 0) return {};

    const QString name = QString::fromUtf8(process.readAllStandardOutput()).trimmed().remove('\'');
    static const QHash<QString, QString> colors = {
        {"blue", "#3584e4"}, {"teal", "#2190a4"}, {"green", "#3a944a"},
        {"yellow", "#c88800"}, {"orange", "#ed5b00"}, {"red", "#e62d42"},
        {"pink", "#d56199"}, {"purple", "#9141ac"}, {"slate", "#6f8396"}
    };
    return colors.value(name);
}

} // namespace

Backend::Backend(QObject *parent) : QObject(parent) {
    m_status = tr("Bereit. Cynap und Rechner müssen im selben Netzwerk sein.");
    readAccent();
    auto *watcher = new QFileSystemWatcher(this);
    const QString dir = QDir::homePath() + "/.local/state/omarchy/current/theme";
    const QString colors = dir + "/colors.toml";
    if (QFileInfo::exists(dir)) watcher->addPath(dir);
    if (QFileInfo::exists(colors)) watcher->addPath(colors);
    auto refreshTheme = [this, watcher, dir, colors] {
        readAccent();
        if (QFileInfo::exists(dir) && !watcher->directories().contains(dir)) watcher->addPath(dir);
        if (QFileInfo::exists(colors) && !watcher->files().contains(colors)) watcher->addPath(colors);
    };
    connect(watcher, &QFileSystemWatcher::directoryChanged, this, refreshTheme);
    connect(watcher, &QFileSystemWatcher::fileChanged, this, refreshTheme);
    qGuiApp->installEventFilter(this);
    if (isGnomeDesktop() && !QStandardPaths::findExecutable("gsettings").isEmpty()) {
        connect(&m_accentMonitor, &QProcess::readyReadStandardOutput, this, [this] {
            m_accentMonitor.readAllStandardOutput();
            readAccent();
        });
        m_accentMonitor.start("gsettings", {"monitor", "org.gnome.desktop.interface", "accent-color"});
    }
    connect(&m_sender, &QProcess::readyReadStandardError, this, [this] {
        appendLog(QString::fromUtf8(m_sender.readAllStandardError()));
    });
    connect(&m_sender, &QProcess::readyReadStandardOutput, this, [this] {
        appendLog(QString::fromUtf8(m_sender.readAllStandardOutput()));
    });
    connect(&m_sender, &QProcess::started, this, [this] {
        m_status = m_audioSilent
            ? tr("Verbindung wird aufgebaut. Die lokale Standardausgabe ist stumm oder auf 0 %; Ton bleibt stumm.")
            : tr("Verbindung wird aufgebaut … lokalen Bildschirm auswählen, falls ein Dialog erscheint.");
        emit changed();
    });
    connect(&m_sender, &QProcess::errorOccurred, this, [this](QProcess::ProcessError) {
        m_status = tr("Sender konnte nicht gestartet werden: %1").arg(m_sender.errorString());
        emit changed();
    });
    connect(&m_sender, &QProcess::finished, this, [this](int code, QProcess::ExitStatus) {
        m_status = code == 0 ? tr("Übertragung beendet.")
                             : tr("Verbindung fehlgeschlagen (Code %1). Siehe Diagnose.").arg(code);
        emit changed();
    });
    connect(&m_scan, &QProcess::finished, this, [this] {
        const QString output = QString::fromUtf8(m_scan.readAllStandardOutput());
        for (const QString &line : output.split('\n')) {
            if (!line.startsWith("=;")) continue;
            const auto parts = line.split(';');
            if (parts.size() < 9 || parts[4] != (m_scanCast ? "_googlecast._tcp" : "_airplay._tcp")) continue;
            const QString ip = parts[7];
            if (!validAddress(ip)) continue;
            addDevice(parts[3], ip);
        }
        startUnicastScan();
    });
    connect(&m_scan, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) startUnicastScan();
    });
}

Backend::~Backend() {
    qGuiApp->removeEventFilter(this);
    stop();
    if (m_scan.state() != QProcess::NotRunning) { m_scan.kill(); m_scan.waitForFinished(1000); }
    if (m_accentMonitor.state() != QProcess::NotRunning) {
        m_accentMonitor.kill();
        m_accentMonitor.waitForFinished(1000);
    }
}

bool Backend::eventFilter(QObject *watched, QEvent *event) {
    if (watched == qGuiApp && event->type() == QEvent::ApplicationPaletteChange) readAccent();
    return QObject::eventFilter(watched, event);
}

bool Backend::validAddress(const QString &address) {
    static const QRegularExpression re("^[A-Za-z0-9][A-Za-z0-9.:-]{0,252}$");
    return re.match(address.trimmed()).hasMatch() && !address.contains("..");
}

bool Backend::validPin(const QString &pin) {
    static const QRegularExpression re("^[0-9]{4,8}$");
    return pin.isEmpty() || re.match(pin).hasMatch();
}

QString Backend::senderPath() const {
    const QString testSender = qEnvironmentVariable("WOLFCAST_TEST_SENDER");
    if (!testSender.isEmpty()) return testSender;
    const QString adjacent = QCoreApplication::applicationDirPath() + "/doubletake-wolfcast";
    if (QFileInfo::exists(adjacent)) return adjacent;
    const QString development = QCoreApplication::applicationDirPath() + "/bin/doubletake-wolfcast";
    if (QFileInfo::exists(development)) return development;
    const QString packaged = QStandardPaths::findExecutable("doubletake-wolfcast");
    if (!packaged.isEmpty()) return packaged;
    return QStandardPaths::findExecutable("doubletake");
}

static QString castSenderPath() {
    const QString testSender = qEnvironmentVariable("WOLFCAST_TEST_CAST_SENDER");
    if (!testSender.isEmpty()) return testSender;
    const QString adjacent = QCoreApplication::applicationDirPath() + "/castmirror-wolfcast";
    if (QFileInfo::exists(adjacent)) return adjacent;
    const QString development = QCoreApplication::applicationDirPath() + "/bin/castmirror-wolfcast";
    if (QFileInfo::exists(development)) return development;
    return QStandardPaths::findExecutable("castmirror-wolfcast");
}

void Backend::readAccent() {
    QFile f(QDir::homePath() + "/.local/state/omarchy/current/theme/colors.toml");
    QString accent;
    if (f.open(QIODevice::ReadOnly)) {
        const QRegularExpression re("^\\s*accent\\s*=\\s*[\"'](#[0-9a-fA-F]{6})[\"']", QRegularExpression::MultilineOption);
        accent = re.match(QString::fromUtf8(f.readAll())).captured(1);
    }
    if (accent.isEmpty()) accent = gnomeAccent();
    if (accent.isEmpty()) accent = QGuiApplication::palette().color(QPalette::Highlight).name();
    if (accent != m_accent) { m_accent = accent; emit changed(); }
}

void Backend::appendLog(const QString &value) {
    static const QRegularExpression ansi("\\x1b\\[[0-9;]*[A-Za-z]");
    const QString clean = QString(value).remove(ansi);
    m_log += clean;
    if (m_log.size() > 16000) m_log = m_log.right(16000);
    if (clean.contains("screen capture started", Qt::CaseInsensitive) || clean.contains("Streaming. Press")) {
        m_status = m_audioSilent ? tr("Übertragung läuft. Lokale Standardausgabe ist stumm oder auf 0 %; kein Ton.")
                                 : tr("Übertragung läuft.");
        QHostAddress target(m_targetAddress);
        if (target.protocol() == QAbstractSocket::IPv4Protocol)
            QSettings("WolfCast", "WolfCast").setValue("lastReceiverIp", target.toString());
    }
    emit changed();
}

void Backend::addDevice(const QString &name, const QString &address) {
    for (const auto &item : m_devices)
        if (item.toMap().value("address").toString() == address) return;
    m_devices.append(QVariantMap{{"name", name}, {"address", address}});
    if (!streaming()) m_status = tr("%1 Gerät(e) gefunden. Suche läuft …").arg(m_devices.size());
    emit changed();
}

void Backend::scan(bool chromecast, const QString &addressHint) {
    if (m_scanInProgress) return;
    m_scanInProgress = true;
    m_scanCast = chromecast;
    m_unicastStarted = false;
    m_devices.clear();
    QHostAddress hint(addressHint.trimmed());
    if (hint.protocol() != QAbstractSocket::IPv4Protocol)
        hint = QHostAddress(QSettings("WolfCast", "WolfCast").value("lastReceiverIp").toString());
    if (hint.protocol() != QAbstractSocket::IPv4Protocol) {
        QFile castConfig(QDir::homePath() + "/.config/castmirror/config.json");
        if (castConfig.open(QIODevice::ReadOnly))
            hint = QHostAddress(QJsonDocument::fromJson(castConfig.readAll()).object()
                                    .value("last_device_ip").toString());
    }
    if (hint.protocol() != QAbstractSocket::IPv4Protocol) {
        for (const QNetworkInterface &iface : QNetworkInterface::allInterfaces()) {
            if (!(iface.flags() & QNetworkInterface::IsUp) || (iface.flags() & QNetworkInterface::IsLoopBack)) continue;
            for (const QNetworkAddressEntry &entry : iface.addressEntries()) {
                const QHostAddress ip = entry.ip();
                if (ip.protocol() == QAbstractSocket::IPv4Protocol && !ip.toString().startsWith("169.254.")) {
                    hint = ip;
                    break;
                }
            }
            if (hint.protocol() == QAbstractSocket::IPv4Protocol) break;
        }
    }
    m_scanPriorityHost = hint.protocol() == QAbstractSocket::IPv4Protocol ? hint.toString() : QString();
    m_scanPrefix = m_scanPriorityHost.left(m_scanPriorityHost.lastIndexOf('.') + 1);
    m_scanHosts.clear();
    m_activeProbes = 0;
    const QString avahi = QStandardPaths::findExecutable("avahi-browse");
    m_status = m_scanPrefix.isEmpty() ? tr("Suche nach Geräten per mDNS …")
                                      : tr("Suche nach Geräten im Netz %1xxx …").arg(m_scanPrefix);
    emit changed();
    if (avahi.isEmpty()) { startUnicastScan(); return; }
    m_scan.start(avahi, {"-ptr", chromecast ? "_googlecast._tcp" : "_airplay._tcp"});
}

void Backend::startUnicastScan() {
    if (m_unicastStarted) return;
    m_unicastStarted = true;
    // mDNS does not cross routers. Probe only the /24 of the supplied, saved,
    // or local IPv4 address, keeping the receiver address first when known.
    if (m_scanPrefix.isEmpty()) {
        m_scanInProgress = false;
        m_status = m_devices.isEmpty() ? tr("Kein Gerät gefunden. IP-Adresse einmalig eingeben.")
                                       : tr("%1 Gerät(e) gefunden.").arg(m_devices.size());
        emit changed();
        return;
    }
    if (!m_scanPriorityHost.isEmpty()) m_scanHosts.append(m_scanPriorityHost);
    for (int host = 1; host <= 254; ++host) {
        const QString ip = m_scanPrefix + QString::number(host);
        if (ip != m_scanPriorityHost) m_scanHosts.append(ip);
    }
    pumpUnicastScan();
}

void Backend::pumpUnicastScan() {
    while (m_activeProbes < 16 && !m_scanHosts.isEmpty()) {
        const QString ip = m_scanHosts.takeFirst();
        QNetworkRequest request(QUrl(QStringLiteral("http://") + ip + QStringLiteral(":8008/setup/eureka_info")));
        request.setTransferTimeout(1200);
        ++m_activeProbes;
        QNetworkReply *reply = m_discoveryNet.get(request);
        connect(reply, &QNetworkReply::finished, this, [this, reply, ip] {
            if (reply->error() == QNetworkReply::NoError) {
                const QJsonObject info = QJsonDocument::fromJson(reply->readAll()).object();
                const QString name = info.value(QStringLiteral("name")).toString();
                if (!name.isEmpty() && info.contains(QStringLiteral("cast_control_version")))
                    addDevice(name, ip);
            }
            reply->deleteLater();
            --m_activeProbes;
            if (m_scanHosts.isEmpty() && m_activeProbes == 0) {
                m_scanInProgress = false;
                if (!streaming())
                    m_status = m_devices.isEmpty() ? tr("Kein Gerät gefunden. IP-Adresse manuell eingeben.")
                                                   : tr("%1 Gerät(e) gefunden.").arg(m_devices.size());
                emit changed();
            } else {
                pumpUnicastScan();
            }
        });
    }
}

void Backend::start(const QString &address, const QString &pin, bool audio, bool chromecast) {
    if (streaming()) return;
    const QString target = address.trimmed();
    if (!validAddress(target)) { m_status = tr("Bitte gültige IP-Adresse oder Hostnamen eingeben."); emit changed(); return; }
    if (!chromecast && !validPin(pin)) { m_status = tr("Die PIN muss 4 bis 8 Ziffern haben."); emit changed(); return; }
    const QString sender = chromecast ? castSenderPath() : senderPath();
    if (sender.isEmpty()) { m_status = tr("Übertragungssender fehlt. Bitte Installationsanleitung lesen."); emit changed(); return; }
    m_log.clear();
    m_targetAddress = target;
    m_audioSilent = false;
    if (audio) {
        const QString pactl = QStandardPaths::findExecutable("pactl");
        if (!pactl.isEmpty()) {
            auto runPactl = [&pactl](const QString &command) {
                QProcess check;
                check.start(pactl, {command, "@DEFAULT_SINK@"});
                if (!check.waitForFinished(1000)) { check.kill(); check.waitForFinished(); return QString(); }
                return check.exitCode() == 0 ? QString::fromUtf8(check.readAllStandardOutput()) : QString();
            };
            const QString mute = runPactl("get-sink-mute");
            const QString volume = runPactl("get-sink-volume");
            const QRegularExpression percent("(\\d+)%");
            auto matches = percent.globalMatch(volume);
            bool hasVolume = false;
            bool audibleVolume = false;
            while (matches.hasNext()) {
                hasVolume = true;
                audibleVolume |= matches.next().captured(1).toInt() > 0;
            }
            m_audioSilent = mute.contains("yes", Qt::CaseInsensitive) || (hasVolume && !audibleVolume);
        }
    }
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    if (!chromecast && !pin.isEmpty()) env.insert("DOUBLETAKE_CODE", pin);
    else env.remove("DOUBLETAKE_CODE");
    m_sender.setProcessEnvironment(env);
    m_sender.setProgram(sender);
    QStringList args;
    if (chromecast) {
        args = {"--device", target, "--display", "0", "--preset", "Balanced"};
        args << (audio ? "--audio" : "--no-audio");
        if (audio) args << "--keep-local-audio";
    } else {
        args = {"-target", target, "-resolution", "1920x1080", "-video-codec", "h264"};
        if (!audio) args << "-no-audio";
    }
    m_sender.setArguments(args);
    m_sender.start();
    // Never let an unattended child wait indefinitely for a terminal PIN prompt.
    m_sender.closeWriteChannel();
}

void Backend::stop() {
    if (!streaming()) return;
    m_sender.terminate();
    if (!m_sender.waitForFinished(2000)) { m_sender.kill(); m_sender.waitForFinished(1000); }
}
