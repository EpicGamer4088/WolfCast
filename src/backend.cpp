#include "backend.h"
#include "discovery.h"
#include <QCoreApplication>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QGuiApplication>
#include <QHostAddress>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QNetworkInterface>
#include <QRegularExpression>
#include <QSet>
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
    m_status = tr("Bereit. Wähle die Übertragungsart und einen erreichbaren Empfänger.");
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
            : m_virtualMonitor.isEmpty()
                ? tr("Verbindung wird aufgebaut … unter Wayland die Bildschirmfreigabe bestätigen.")
                : tr("Im Freigabedialog den zusätzlichen Monitor %1 auswählen.").arg(m_virtualMonitor);
        emit changed();
    });
    connect(&m_sender, &QProcess::errorOccurred, this, [this](QProcess::ProcessError) {
        if (m_sender.state() == QProcess::NotRunning) removeVirtualMonitor();
        m_status = tr("Sender konnte nicht gestartet werden: %1").arg(m_sender.errorString());
        emit changed();
    });
    connect(&m_sender, &QProcess::finished, this, [this](int code, QProcess::ExitStatus) {
        removeVirtualMonitor();
        m_awaitingAirPlayCode = false;
        const bool castConnectionFailed = !m_airPlay && m_log.contains("TCP connection to");
        const bool castTlsFailed = !m_airPlay && m_log.contains("SSL handshake failed");
        m_status = code != 0 && castTlsFailed
            ? tr("Der TLS-Verbindungsaufbau zum Cast-Empfänger ist fehlgeschlagen. Siehe Diagnose.")
            : code != 0 && castConnectionFailed
            ? tr("Chromecast-Verbindung zum Empfänger fehlgeschlagen (TCP 8009). Siehe Diagnose.")
            : code == 0 ? tr("Übertragung beendet.")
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
            addDevice(parts[3], ip, parts[8].toInt());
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
    if (m_airPlay && QRegularExpression(
            "Enter the (?:PIN shown|receiver.s (?:configured|pairing) password|code shown)[^\\r\\n]*: $")
            .match(m_log).hasMatch()) {
        m_awaitingAirPlayCode = true;
        m_status = tr("AirPlay wartet auf den Code oder das Passwort des Empfängers.");
    }
    if (m_log.size() > 16000) m_log = m_log.right(16000);
    if (clean.contains("screen capture started", Qt::CaseInsensitive) || clean.contains("Streaming. Press")) {
        m_status = m_audioSilent ? tr("Übertragung läuft. Lokale Standardausgabe ist stumm oder auf 0 %; kein Ton.")
                                 : tr("Übertragung läuft.");
        QHostAddress target(m_targetAddress);
        if (target.protocol() == QAbstractSocket::IPv4Protocol) {
            QSettings settings("WolfCast", "WolfCast");
            const QString ip = target.toString();
            settings.setValue("lastReceiverIp", ip);
            QStringList known = settings.value("knownReceiverIps").toStringList();
            known.removeAll(ip);
            known.prepend(ip);
            while (known.size() > 16) known.removeLast();
            settings.setValue("knownReceiverIps", known);
        }
    }
    emit changed();
}

void Backend::addDevice(const QString &name, const QString &address, int port) {
    for (const auto &item : m_devices)
        if (item.toMap().value("address").toString() == address) return;
    m_devices.append(QVariantMap{{"name", name}, {"address", address}, {"port", port}});
    if (!streaming())
        m_status = tr("%1 Gerät(e) gefunden. Suche: %2/%3 Adressen …")
                       .arg(m_devices.size()).arg(m_scanIndex).arg(m_scanHosts.size());
    emit changed();
}

QString Backend::searchNetworks() const {
    return QSettings("WolfCast", "WolfCast").value("searchNetworks").toString();
}

bool Backend::saveSearchNetworks(const QString &networks) {
    const QStringList ranges = networks.split(QRegularExpression("[,;\\s]+"), Qt::SkipEmptyParts);
    int total = 0;
    for (const QString &range : ranges) {
        const QStringList hosts = Discovery::hostsForSubnet(range, 4096);
        if (hosts.isEmpty() || total + hosts.size() > 8192) {
            m_status = tr("Ungültiger oder zu großer Suchbereich: %1. Bitte IPv4-Netze bis /20 angeben.").arg(range);
            emit changed();
            return false;
        }
        total += hosts.size();
    }
    QSettings("WolfCast", "WolfCast").setValue("searchNetworks", networks.trimmed());
    m_status = tr("Suchbereiche gespeichert.");
    emit changed();
    return true;
}

void Backend::scan(bool chromecast, const QString &addressHint, const QString &extraNetworks) {
    if (m_scanInProgress) return;
    m_scanInProgress = true;
    m_scanCast = chromecast;
    m_unicastStarted = false;
    m_devices.clear();
    m_scanHosts.clear();
    m_scanIndex = 0;
    m_scanRanges = 0;
    m_scanSkippedBroadRange = false;
    m_activeProbes = 0;

    const QStringList requestedRanges = extraNetworks.split(QRegularExpression("[,;\\s]+"), Qt::SkipEmptyParts);
    QList<QStringList> extraHosts;
    int extraCount = 0;
    for (const QString &range : requestedRanges) {
        const QStringList hosts = Discovery::hostsForSubnet(range, 4096);
        if (hosts.isEmpty() || extraCount + hosts.size() > 8192) {
            m_scanInProgress = false;
            m_status = tr("Ungültiger oder zu großer Suchbereich: %1. Bitte IPv4-Netze bis /20 angeben.").arg(range);
            emit changed();
            return;
        }
        extraCount += hosts.size();
        extraHosts.append(hosts);
    }

    QSettings settings("WolfCast", "WolfCast");
    QSet<QString> seen;
    auto addHost = [this, &seen](const QString &ip) {
        const QHostAddress address(ip);
        if (address.protocol() != QAbstractSocket::IPv4Protocol) return;
        const QString normalized = address.toString();
        if (seen.contains(normalized) || m_scanHosts.size() >= 8192) return;
        seen.insert(normalized);
        m_scanHosts.append(normalized);
    };
    auto addRange = [this, &addHost](const QString &range, int limit) {
        const QStringList hosts = Discovery::hostsForSubnet(range, limit);
        if (hosts.isEmpty() || m_scanHosts.size() + hosts.size() > 8192) {
            m_scanSkippedBroadRange = true;
            return;
        }
        for (const QString &ip : hosts) addHost(ip);
        ++m_scanRanges;
    };

    QStringList familiarIps = settings.value("knownReceiverIps").toStringList();
    familiarIps.prepend(settings.value("lastReceiverIp").toString());
    familiarIps.prepend(addressHint.trimmed());
    familiarIps.removeDuplicates();
    for (const QString &ip : familiarIps) addHost(ip);

    for (const QStringList &hosts : extraHosts) {
        for (const QString &ip : hosts) addHost(ip);
        ++m_scanRanges;
    }
    for (const QString &ip : familiarIps) {
        const QHostAddress address(ip);
        if (address.protocol() == QAbstractSocket::IPv4Protocol)
            addRange(address.toString() + "/24", 1024);
    }

    const QString ipCommand = QStandardPaths::findExecutable("ip");
    if (!ipCommand.isEmpty()) {
        QProcess routes;
        routes.start(ipCommand, {"-j", "-4", "route", "show"});
        const bool finished = routes.waitForFinished(1000);
        if (!finished) { routes.kill(); routes.waitForFinished(1000); }
        if (finished && routes.exitStatus() == QProcess::NormalExit &&
            routes.exitCode() == 0) {
            const QJsonArray entries = QJsonDocument::fromJson(routes.readAllStandardOutput()).array();
            for (const QJsonValue &entry : entries) {
                const QJsonObject route = entry.toObject();
                const QString type = route.value("type").toString();
                if (!type.isEmpty() && type != "unicast") continue;
                QString destination = route.value("dst").toString();
                if (destination.isEmpty() || destination == "default") continue;
                if (!destination.contains('/')) destination += "/32";
                addRange(destination, 1024);
            }
        }
    }

    for (const QNetworkInterface &iface : QNetworkInterface::allInterfaces()) {
        if (!(iface.flags() & QNetworkInterface::IsUp) ||
            !(iface.flags() & QNetworkInterface::IsRunning) ||
            (iface.flags() & QNetworkInterface::IsLoopBack)) continue;
        for (const QNetworkAddressEntry &entry : iface.addressEntries()) {
            const QHostAddress ip = entry.ip();
            if (ip.protocol() != QAbstractSocket::IPv4Protocol) continue;
            const int prefix = entry.prefixLength();
            const QString network = ip.toString() + "/" + QString::number(prefix >= 0 ? prefix : 24);
            if (Discovery::hostsForSubnet(network, 1024).isEmpty()) {
                m_scanSkippedBroadRange = true;
                addRange(ip.toString() + "/24", 1024);
            } else {
                addRange(network, 1024);
            }
        }
    }

    const QString avahi = QStandardPaths::findExecutable("avahi-browse");
    m_status = tr("Suche per mDNS und in %1 Netzen (%2 Adressen) …")
                   .arg(m_scanRanges).arg(m_scanHosts.size());
    emit changed();
    if (avahi.isEmpty()) { startUnicastScan(); return; }
    m_scan.start(avahi, {"-ptr", chromecast ? "_googlecast._tcp" : "_airplay._tcp"});
}

void Backend::startUnicastScan() {
    if (m_unicastStarted) return;
    m_unicastStarted = true;
    if (m_scanHosts.isEmpty()) {
        m_scanInProgress = false;
        m_status = m_devices.isEmpty() ? tr("Kein Gerät gefunden. IP-Adresse oder Suchnetz eingeben.")
                                       : tr("%1 Gerät(e) gefunden.").arg(m_devices.size());
        emit changed();
        return;
    }
    pumpUnicastScan();
}

void Backend::pumpUnicastScan() {
    while (m_activeProbes < 24 && m_scanIndex < m_scanHosts.size()) {
        const QString ip = m_scanHosts.at(m_scanIndex++);
        QNetworkRequest request(QUrl(QStringLiteral("http://") + ip +
                                    (m_scanCast ? QStringLiteral(":8008/setup/eureka_info")
                                                : QStringLiteral(":7000/info"))));
        request.setTransferTimeout(1200);
        ++m_activeProbes;
        QNetworkReply *reply = m_discoveryNet.get(request);
        connect(reply, &QNetworkReply::finished, this, [this, reply, ip] {
            if (reply->error() == QNetworkReply::NoError) {
                const QByteArray body = reply->readAll();
                if (m_scanCast) {
                    const QJsonObject info = QJsonDocument::fromJson(body).object();
                    const QString name = info.value(QStringLiteral("name")).toString();
                    if (!name.isEmpty() && info.contains(QStringLiteral("cast_control_version")))
                        addDevice(name, ip);
                } else if (body.startsWith("bplist00") || body.contains("<plist")) {
                    addDevice(tr("AirPlay-Gerät"), ip);
                }
            }
            reply->deleteLater();
            --m_activeProbes;
            if (m_scanIndex == m_scanHosts.size() && m_activeProbes == 0) {
                m_scanInProgress = false;
                if (!streaming())
                    m_status = m_devices.isEmpty() ? tr("Kein Gerät gefunden. Bei getrennten Netzen einen Suchbereich eintragen.")
                                                   : tr("%1 Gerät(e) gefunden.").arg(m_devices.size());
                if (m_scanSkippedBroadRange)
                    m_status += tr(" Große Netze wurden nicht vollständig durchsucht; bei Bedarf kleinere Suchbereiche eintragen.");
                emit changed();
            } else {
                pumpUnicastScan();
            }
        });
    }
    if (m_scanIndex > 0 && m_scanIndex % 128 == 0 && !streaming()) {
        m_status = tr("%1 Gerät(e) gefunden. Suche: %2/%3 Adressen …")
                       .arg(m_devices.size()).arg(m_scanIndex).arg(m_scanHosts.size());
        emit changed();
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
    m_airPlay = !chromecast;
    m_awaitingAirPlayCode = false;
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
    if (m_portalVirtual) env.insert("WOLFCAST_PORTAL_VIRTUAL", "1");
    else env.remove("WOLFCAST_PORTAL_VIRTUAL");
    if (m_captureSettings && chromecast)
        env.insert("CASTMIRROR_CONFIG_DIR", m_captureSettings->path());
    m_sender.setProcessEnvironment(env);
    m_sender.setProgram(sender);
    QStringList args;
    if (chromecast) {
        args = {"--device", target, "--display", "0", "--preset", "Balanced"};
        args << (audio ? "--audio" : "--no-audio");
        if (audio) args << "--keep-local-audio";
    } else {
        args = {"-target", target};
        if (m_captureSettings && !m_portalVirtual) args << "-creds" << m_captureSettings->filePath("credentials.json");
        if (!m_scanCast) {
            for (const QVariant &entry : m_devices) {
                const auto device = entry.toMap();
                const int port = device.value("port").toInt();
                if (device.value("address").toString() == target && port > 0 && port <= 65535) {
                    args << "-port" << QString::number(port);
                    break;
                }
            }
        }
        if (!audio) args << "-no-audio";
    }
    m_sender.setArguments(args);
    m_sender.start();
}

void Backend::submitAirPlayCode(const QString &code) {
    if (!m_awaitingAirPlayCode || code.isEmpty() || code.contains('\n') || code.contains('\r')) return;
    m_awaitingAirPlayCode = false;
    m_sender.write(code.toUtf8() + '\n');
    m_status = tr("AirPlay-Kopplung läuft …");
    emit changed();
}

void Backend::stop() {
    if (!streaming()) { removeVirtualMonitor(); return; }
    m_sender.terminate();
    if (!m_sender.waitForFinished(2000)) { m_sender.kill(); m_sender.waitForFinished(1000); }
}

namespace {

bool virtualPortalDesktop() {
    const auto desktop = qEnvironmentVariable("XDG_CURRENT_DESKTOP").toLower().split(':');
    return !qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY") &&
           (desktop.contains("gnome") || desktop.contains("kde") || desktop.contains("plasma"));
}

bool swaySession() {
    return !qEnvironmentVariableIsEmpty("SWAYSOCK") &&
           !QStandardPaths::findExecutable("swaymsg").isEmpty();
}

bool runDisplayCommand(const QString &program, const QStringList &args, QByteArray &output) {
    QProcess command;
    command.start(program, args);
    if (!command.waitForFinished(1500)) {
        command.kill();
        command.waitForFinished(500);
        return false;
    }
    output = command.readAllStandardOutput();
    return command.exitStatus() == QProcess::NormalExit && command.exitCode() == 0;
}

} // namespace

bool Backend::canExtend() const {
    return virtualPortalDesktop() || swaySession() || (!qEnvironmentVariableIsEmpty("HYPRLAND_INSTANCE_SIGNATURE") &&
                            !QStandardPaths::findExecutable("hyprctl").isEmpty());
}

bool Backend::canSetVirtualResolution() const {
    return canExtend() && !virtualPortalDesktop();
}

QStringList Backend::virtualResolutions() const {
    return {"1920x1080", "1280x720", "1600x900", "2560x1440", "3840x2160"};
}

QString Backend::virtualResolution() const {
    const auto choices = virtualResolutions();
    const QString saved = QSettings("WolfCast", "WolfCast").value("virtualResolution").toString();
    return choices.contains(saved) ? saved : choices.first();
}

void Backend::saveVirtualResolution(const QString &resolution) {
    if (virtualResolutions().contains(resolution))
        QSettings("WolfCast", "WolfCast").setValue("virtualResolution", resolution);
}

bool Backend::createVirtualMonitor() {
    if (!canExtend()) return false;
    const bool sway = swaySession();
    const QString shell = sway ? "swaymsg" : "hyprctl";
    const auto outputs = [&] {
        QByteArray output;
        const QStringList args = sway ? QStringList{"-r", "-t", "get_outputs"}
                                      : QStringList{"-j", "monitors", "all"};
        QStringList names;
        if (!runDisplayCommand(shell, args, output)) return names;
        for (const auto &monitor : QJsonDocument::fromJson(output).array())
            names.append(monitor.toObject().value("name").toString());
        return names;
    };
    const auto previous = outputs();
    if (previous.isEmpty()) return false;

    QByteArray output;
    const QStringList create = sway ? QStringList{"create_output"}
                                    : QStringList{"output", "create", "headless"};
    if (!runDisplayCommand(shell, create, output)) return false;

    static const QRegularExpression headless("^HEADLESS-[0-9]+$");
    for (const QString &name : outputs()) {
        if (headless.match(name).hasMatch() && !previous.contains(name)) {
            m_virtualMonitor = name;
            m_virtualMonitorOnSway = sway;
            const QString mode = virtualResolution() + "@60";
            bool configured;
            if (sway) {
                configured = runDisplayCommand(shell, {"output", name, "mode", "--custom", mode}, output);
            } else {
                const QString lua = QStringLiteral(
                    "hl.monitor({ output = \"%1\", mode = \"%2\", position = \"auto\", scale = 1 })")
                    .arg(name, mode);
                configured = runDisplayCommand(shell, {"-r", "eval", lua}, output) &&
                             output.trimmed().endsWith("ok");
                if (!configured)
                    configured = runDisplayCommand(shell, {"-r", "keyword", "monitor",
                        name + "," + mode + ",auto,1"}, output) && output.trimmed().endsWith("ok");
            }
            if (!configured) removeVirtualMonitor();
            return configured;
        }
    }
    return false;
}

void Backend::removeVirtualMonitor() {
    if (!m_virtualMonitor.isEmpty()) {
        QByteArray output;
        const bool sway = m_virtualMonitorOnSway;
        const QStringList args = sway ? QStringList{"output", m_virtualMonitor, "unplug"}
                                      : QStringList{"output", "remove", m_virtualMonitor};
        if (!runDisplayCommand(sway ? "swaymsg" : "hyprctl", args, output))
            m_log += tr("Virtueller Monitor %1 konnte nicht entfernt werden.\n").arg(m_virtualMonitor);
        m_virtualMonitor.clear();
    }
    m_portalVirtual = false;
    m_captureSettings.reset();
}

void Backend::startExtended(const QString &address, const QString &pin, bool audio, bool chromecast) {
    if (streaming()) return;
    m_portalVirtual = virtualPortalDesktop();
    if (!m_portalVirtual && !createVirtualMonitor()) {
        m_status = tr("Die Desktop-Sitzung konnte keinen zusätzlichen Monitor erstellen.");
        emit changed();
        return;
    }
    m_captureSettings = std::make_unique<QTemporaryDir>();
    if (!m_captureSettings->isValid()) {
        removeVirtualMonitor();
        m_status = tr("Temporäre Aufnahmeeinstellungen konnten nicht erstellt werden.");
        emit changed();
        return;
    }
    start(address, pin, audio, chromecast);
    if (!streaming()) removeVirtualMonitor();
    else if (!m_virtualMonitor.isEmpty()) {
        appendLog(tr("Im Freigabedialog den zusätzlichen Monitor %1 auswählen.\n").arg(m_virtualMonitor));
    }
}
