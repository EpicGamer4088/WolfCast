#include <QtTest>
#include <QFile>
#include <QTemporaryDir>
#include "backend.h"

class WolfCastTests : public QObject {
    Q_OBJECT
private slots:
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
