#include <QtTest>
#include <QFile>
#include <QDir>
#include <QGuiApplication>
#include <QPalette>
#include <QTemporaryDir>
#include "backend.h"
#include "discovery.h"

class WolfCastTests : public QObject {
    Q_OBJECT
private slots:
    void savesOptionalSearchNetworks() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QByteArray oldConfigHome = qgetenv("XDG_CONFIG_HOME");
        qputenv("XDG_CONFIG_HOME", dir.path().toUtf8());
        {
            Backend backend;
            QCOMPARE(backend.searchNetworks(), QString());
            QVERIFY(backend.saveSearchNetworks("192.0.2.0/24, 198.51.100.0/24"));
            QCOMPARE(backend.searchNetworks(), QString("192.0.2.0/24, 198.51.100.0/24"));
            QVERIFY(!backend.saveSearchNetworks("10.0.0.0/8"));
            QCOMPARE(backend.searchNetworks(), QString("192.0.2.0/24, 198.51.100.0/24"));
            QVERIFY(backend.saveSearchNetworks(""));
            QCOMPARE(backend.searchNetworks(), QString());
        }
        if (oldConfigHome.isNull()) qunsetenv("XDG_CONFIG_HOME");
        else qputenv("XDG_CONFIG_HOME", oldConfigHome);
    }
    void expandsBoundedIpv4SearchRanges() {
        const QStringList hosts = Discovery::hostsForSubnet("192.0.2.0/24", 254);
        QCOMPARE(hosts.size(), 254);
        QCOMPARE(hosts.first(), QString("192.0.2.1"));
        QCOMPARE(hosts.last(), QString("192.0.2.254"));
        QCOMPARE(Discovery::hostsForSubnet("192.0.2.248/24", 254).first(), hosts.first());
        QCOMPARE(Discovery::hostsForSubnet("10.1.0.0/16", 4096).size(), 0);
        QCOMPARE(Discovery::hostsForSubnet("192.0.2.0/31", 2).size(), 2);
        QVERIFY(Discovery::hostsForSubnet("not-a-subnet", 4096).isEmpty());
    }
    void rejectsUnboundedManualSearch() {
        Backend backend;
        backend.scan(true, "", "192.168.0.0/16");
        QVERIFY(backend.status().contains("zu großer Suchbereich"));
    }
    void followsGnomeAccent() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QByteArray oldHome = qgetenv("HOME");
        const QByteArray oldDesktop = qgetenv("XDG_CURRENT_DESKTOP");
        const QByteArray oldPath = qgetenv("PATH");
        QFile accentFile(dir.filePath("accent"));
        QVERIFY(accentFile.open(QIODevice::WriteOnly));
        accentFile.write("'pink'\n");
        accentFile.close();
        QFile script(dir.filePath("gsettings"));
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\n"
                     "if [ \"$1\" = get ]; then cat \"$HOME/accent\"; exit; fi\n"
                     "sleep 0.2\n"
                     "printf \"'purple'\\n\" > \"$HOME/accent\"\n"
                     "printf \"accent-color: 'purple'\\n\"\n");
        script.close();
        QVERIFY(QFile::setPermissions(script.fileName(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        qputenv("HOME", dir.path().toUtf8());
        qputenv("XDG_CURRENT_DESKTOP", "GNOME");
        qputenv("PATH", dir.path().toUtf8() + ':' + oldPath);
        {
            Backend backend;
            QCOMPARE(backend.accent(), QString("#d56199"));
            QTRY_COMPARE(backend.accent(), QString("#9141ac"));
        }
        qputenv("HOME", oldHome);
        qputenv("XDG_CURRENT_DESKTOP", oldDesktop);
        qputenv("PATH", oldPath);
    }
    void usesDesktopPaletteWithoutGnome() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QByteArray oldHome = qgetenv("HOME");
        const QByteArray oldDesktop = qgetenv("XDG_CURRENT_DESKTOP");
        qputenv("HOME", dir.path().toUtf8());
        qputenv("XDG_CURRENT_DESKTOP", "KDE");
        {
            Backend backend;
            QCOMPARE(backend.accent(), QGuiApplication::palette().color(QPalette::Highlight).name());
        }
        qputenv("HOME", oldHome);
        qputenv("XDG_CURRENT_DESKTOP", oldDesktop);
    }
    void acceptsReceiverAddresses() {
        QVERIFY(Backend::validAddress("192.168.1.42"));
        QVERIFY(Backend::validAddress("cynap.local"));
        QVERIFY(!Backend::validAddress(""));
        QVERIFY(!Backend::validAddress("host name"));
        QVERIFY(!Backend::validAddress("127.0.0.1; rm -rf x"));
    }
    void acceptsCurrentPinOnly() {
        QVERIFY(Backend::validPin(""));
        QVERIFY(Backend::validPin("0123"));
        QVERIFY(Backend::validPin("12345678"));
        QVERIFY(!Backend::validPin("123"));
        QVERIFY(!Backend::validPin("1234x"));
    }
    void sendsAirPlayCodeToRunningSender() {
        QTemporaryDir dir;
        QFile script(dir.filePath("sender"));
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\nprintf 'Enter the PIN shown on the receiver: '\n"
                     "IFS= read -r code\n[ \"$code\" = 1234 ]\n");
        script.close();
        QVERIFY(QFile::setPermissions(script.fileName(), QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        qputenv("WOLFCAST_TEST_SENDER", script.fileName().toUtf8());
        Backend backend;
        backend.start("192.0.2.10", "", false, false);
        qunsetenv("WOLFCAST_TEST_SENDER");
        QTRY_VERIFY(backend.awaitingAirPlayCode());
        backend.submitAirPlayCode("1234");
        QTRY_VERIFY(!backend.streaming());
        QCOMPARE(backend.status(), QString("Übertragung beendet."));
    }
    void pinDoesNotForcePairSetup() {
        QTemporaryDir dir;
        const QString sender = dir.filePath("sender");
        const QString result = dir.filePath("arguments");
        QFile script(sender);
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\nprintf '%s\\n' \"$@\" > \"$WOLFCAST_TEST_RESULT\"\n");
        script.close();
        QVERIFY(QFile::setPermissions(sender, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        qputenv("WOLFCAST_TEST_SENDER", sender.toUtf8());
        qputenv("WOLFCAST_TEST_RESULT", result.toUtf8());
        {
            Backend backend;
            backend.start("192.0.2.10", "1234", false, false);
            QTRY_VERIFY(QFile::exists(result));
        }
        qunsetenv("WOLFCAST_TEST_SENDER");
        qunsetenv("WOLFCAST_TEST_RESULT");
        QFile output(result);
        QVERIFY(output.open(QIODevice::ReadOnly));
        const QByteArray args = output.readAll();
        QVERIFY(args.contains("-target\n192.0.2.10\n"));
        QVERIFY(!args.contains("-pair"));
    }
    void castUsesVerifiedProtocolAndAddress() {
        QTemporaryDir dir;
        const QString sender = dir.filePath("sender");
        const QString result = dir.filePath("arguments");
        QFile script(sender);
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\nprintf '%s\\n' \"$@\" > \"$WOLFCAST_TEST_RESULT\"\n");
        script.close();
        QVERIFY(QFile::setPermissions(sender, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        qputenv("WOLFCAST_TEST_CAST_SENDER", sender.toUtf8());
        qputenv("WOLFCAST_TEST_RESULT", result.toUtf8());
        {
            Backend backend;
            backend.start("192.0.2.20", "", false, true);
            QTRY_VERIFY(QFile::exists(result));
        }
        qunsetenv("WOLFCAST_TEST_CAST_SENDER");
        qunsetenv("WOLFCAST_TEST_RESULT");
        QFile output(result);
        QVERIFY(output.open(QIODevice::ReadOnly));
        const QByteArray args = output.readAll();
        QVERIFY(args.contains("--device\n192.0.2.20\n"));
        QVERIFY(args.contains("--no-audio"));
        QVERIFY(!args.contains("--no-verify"));
    }
    void castAudioChoiceOverridesSenderConfig() {
        QTemporaryDir dir;
        const QString sender = dir.filePath("sender");
        const QString result = dir.filePath("arguments");
        QFile script(sender);
        QVERIFY(script.open(QIODevice::WriteOnly));
        script.write("#!/bin/sh\nprintf '%s\\n' \"$@\" > \"$WOLFCAST_TEST_RESULT\"\n");
        script.close();
        QVERIFY(QFile::setPermissions(sender, QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
        qputenv("WOLFCAST_TEST_CAST_SENDER", sender.toUtf8());
        qputenv("WOLFCAST_TEST_RESULT", result.toUtf8());
        {
            Backend backend;
            backend.start("192.0.2.20", "", true, true);
            QTRY_VERIFY(QFile::exists(result));
        }
        qunsetenv("WOLFCAST_TEST_CAST_SENDER");
        qunsetenv("WOLFCAST_TEST_RESULT");
        QFile output(result);
        QVERIFY(output.open(QIODevice::ReadOnly));
        const QByteArray args = output.readAll();
        QVERIFY(args.contains("--audio\n"));
        QVERIFY(args.contains("--keep-local-audio\n"));
        QVERIFY(!args.contains("--no-audio"));
    }
};
QTEST_MAIN(WolfCastTests)
#include "wolfcast_tests.moc"
