#include <QtTest>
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
};
QTEST_MAIN(WolfCastTests)
#include "wolfcast_tests.moc"
