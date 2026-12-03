#pragma once
#include <QObject>
#include <QProcess>
#include <QNetworkAccessManager>
#include <QVariantList>
#include <QTemporaryDir>
#include <memory>

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool awaitingAirPlayCode READ awaitingAirPlayCode NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(QString log READ log NOTIFY changed)
    Q_PROPERTY(bool streaming READ streaming NOTIFY changed)
    Q_PROPERTY(QVariantList devices READ devices NOTIFY changed)
    Q_PROPERTY(QString accent READ accent NOTIFY changed)
    Q_PROPERTY(QString searchNetworks READ searchNetworks NOTIFY changed)
public:
    explicit Backend(QObject *parent = nullptr);
    ~Backend() override;
    QString status() const { return m_status; }
    QString log() const { return m_log; }
    bool awaitingAirPlayCode() const { return m_awaitingAirPlayCode; }
    Q_INVOKABLE void submitAirPlayCode(const QString &code);
    bool streaming() const { return m_sender.state() != QProcess::NotRunning; }
    QVariantList devices() const { return m_devices; }
    QString accent() const { return m_accent; }
    QString searchNetworks() const;
    Q_INVOKABLE bool saveSearchNetworks(const QString &networks);
    Q_INVOKABLE void scan(bool chromecast, const QString &addressHint, const QString &extraNetworks);
    Q_INVOKABLE void start(const QString &address, const QString &pin, bool audio, bool chromecast);
    Q_INVOKABLE void stop();
    Q_INVOKABLE bool canExtend() const;
    Q_INVOKABLE bool canSetVirtualResolution() const;
    Q_INVOKABLE QStringList virtualResolutions() const;
    Q_INVOKABLE QString virtualResolution() const;
    Q_INVOKABLE void saveVirtualResolution(const QString &resolution);
    Q_INVOKABLE void startExtended(const QString &address, const QString &pin, bool audio, bool chromecast);
    static bool validAddress(const QString &address);
    static bool validPin(const QString &pin);
private:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void appendLog(const QString &value);
    void readAccent();
    QString senderPath() const;
    void addDevice(const QString &name, const QString &address, int port = 0);
    void startUnicastScan();
    void pumpUnicastScan();
    bool createVirtualMonitor();
    void removeVirtualMonitor();
    QString m_virtualMonitor;
    bool m_portalVirtual = false;
    bool m_virtualMonitorOnSway = false;
    std::unique_ptr<QTemporaryDir> m_captureSettings;
    bool m_airPlay = false;
    bool m_awaitingAirPlayCode = false;
    QProcess m_sender;
    QProcess m_scan;
    QNetworkAccessManager m_discoveryNet;
    bool m_scanCast = false;
    bool m_scanInProgress = false;
    bool m_unicastStarted = false;
    bool m_audioSilent = false;
    QString m_targetAddress;
    QStringList m_scanHosts;
    int m_scanIndex = 0;
    int m_scanRanges = 0;
    bool m_scanSkippedBroadRange = false;
    int m_activeProbes = 0;
    QVariantList m_devices;
    QString m_status;
    QString m_log;
    QString m_accent;
    QProcess m_accentMonitor;
signals:
    void changed();
};
