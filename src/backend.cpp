#include "backend.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QTimer>

Backend::Backend(QObject *parent) : QObject(parent) {
    m_status = tr("Bereit. Cynap und Rechner müssen im selben Netzwerk sein.");
    readAccent();
    auto *watcher = new QFileSystemWatcher(this);
    const QString dir = QDir::homePath() + "/.local/state/omarchy/current/theme";
    if (QFileInfo::exists(dir)) watcher->addPath(dir);
    connect(watcher, &QFileSystemWatcher::directoryChanged, this, [this, watcher, dir] {
        readAccent();
        if (QFileInfo::exists(dir) && !watcher->directories().contains(dir)) watcher->addPath(dir);
    });
    connect(&m_sender, &QProcess::readyReadStandardError, this, [this] {
        appendLog(QString::fromUtf8(m_sender.readAllStandardError()));
    });
    connect(&m_sender, &QProcess::readyReadStandardOutput, this, [this] {
        appendLog(QString::fromUtf8(m_sender.readAllStandardOutput()));
    });
    connect(&m_sender, &QProcess::started, this, [this] {
        m_status = tr("Verbindung wird aufgebaut … lokalen Bildschirm auswählen, falls ein Dialog erscheint.");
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
        m_devices.clear();
        for (const QString &line : output.split('\n')) {
            if (!line.startsWith("=;")) continue;
            const auto parts = line.split(';');
            if (parts.size() < 9 || parts[4] != (m_scanCast ? "_googlecast._tcp" : "_airplay._tcp")) continue;
            const QString ip = parts[7];
            if (!validAddress(ip)) continue;
            bool found = false;
            for (const auto &item : m_devices)
                if (item.toMap().value("address").toString() == ip) found = true;
            if (!found) m_devices.append(QVariantMap{{"name", parts[3]}, {"address", ip}});
        }
        m_status = m_devices.isEmpty() ? tr("Kein Gerät gefunden. IP-Adresse manuell eingeben.")
                                       : tr("%1 Gerät(e) gefunden.").arg(m_devices.size());
        emit changed();
    });
}

Backend::~Backend() {
    stop();
    if (m_scan.state() != QProcess::NotRunning) { m_scan.kill(); m_scan.waitForFinished(1000); }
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
    const QString local = QCoreApplication::applicationDirPath() + "/../vendor/extracted/usr/bin/doubletake";
    if (QFileInfo::exists(local)) return QFileInfo(local).canonicalFilePath();
    const QString adjacent = QCoreApplication::applicationDirPath() + "/doubletake-wolfcast";
    if (QFileInfo::exists(adjacent)) return adjacent;
    const QString packaged = QStandardPaths::findExecutable("doubletake-wolfcast");
    if (!packaged.isEmpty()) return packaged;
    return QStandardPaths::findExecutable("doubletake");
}

static QString castSenderPath() {
    const QString testSender = qEnvironmentVariable("WOLFCAST_TEST_CAST_SENDER");
    if (!testSender.isEmpty()) return testSender;
    const QString local = QCoreApplication::applicationDirPath() + "/../vendor/castmirror/castmirror";
    if (QFileInfo::exists(local)) return QFileInfo(local).canonicalFilePath();
    const QString adjacent = QCoreApplication::applicationDirPath() + "/castmirror-wolfcast";
    if (QFileInfo::exists(adjacent)) return adjacent;
    return QStandardPaths::findExecutable("castmirror-wolfcast");
}

void Backend::readAccent() {
    QFile f(QDir::homePath() + "/.local/state/omarchy/current/theme/colors.toml");
    if (!f.open(QIODevice::ReadOnly)) return;
    const QRegularExpression re("^\\s*accent\\s*=\\s*[\"'](#[0-9a-fA-F]{6})[\"']", QRegularExpression::MultilineOption);
    const auto match = re.match(QString::fromUtf8(f.readAll()));
    if (match.hasMatch() && match.captured(1) != m_accent) { m_accent = match.captured(1); emit changed(); }
}

void Backend::appendLog(const QString &value) {
    static const QRegularExpression ansi("\\x1b\\[[0-9;]*[A-Za-z]");
    const QString clean = QString(value).remove(ansi);
    m_log += clean;
    if (m_log.size() > 16000) m_log = m_log.right(16000);
    if (clean.contains("screen capture started", Qt::CaseInsensitive) || clean.contains("Streaming. Press"))
        m_status = tr("Übertragung läuft.");
    emit changed();
}

void Backend::scan(bool chromecast) {
    if (m_scan.state() != QProcess::NotRunning) return;
    m_scanCast = chromecast;
    const QString avahi = QStandardPaths::findExecutable("avahi-browse");
    if (avahi.isEmpty()) { m_status = tr("avahi-browse fehlt. IP-Adresse manuell eingeben."); emit changed(); return; }
    m_status = chromecast ? tr("Suche nach Chromecast-Empfängern …") : tr("Suche nach AirPlay-Empfängern …"); emit changed();
    m_scan.start(avahi, {"-ptr", chromecast ? "_googlecast._tcp" : "_airplay._tcp"});
}

void Backend::start(const QString &address, const QString &pin, bool audio, bool chromecast) {
    if (streaming()) return;
    const QString target = address.trimmed();
    if (!validAddress(target)) { m_status = tr("Bitte gültige IP-Adresse oder Hostnamen eingeben."); emit changed(); return; }
    if (!chromecast && !validPin(pin)) { m_status = tr("Die PIN muss 4 bis 8 Ziffern haben."); emit changed(); return; }
    const QString sender = chromecast ? castSenderPath() : senderPath();
    if (sender.isEmpty()) { m_status = tr("Übertragungssender fehlt. Bitte Installationsanleitung lesen."); emit changed(); return; }
    m_log.clear();
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    if (!chromecast && !pin.isEmpty()) env.insert("DOUBLETAKE_CODE", pin);
    else env.remove("DOUBLETAKE_CODE");
    m_sender.setProcessEnvironment(env);
    m_sender.setProgram(sender);
    QStringList args;
    if (chromecast) {
        args = {"--device", target, "--display", "0", "--preset", "Balanced"};
        if (!audio) args << "--no-audio";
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
