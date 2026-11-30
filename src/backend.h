#pragma once
#include <QObject>
#include <QProcess>
#include <QVariantList>

class Backend : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(QString log READ log NOTIFY changed)
    Q_PROPERTY(bool streaming READ streaming NOTIFY changed)
    Q_PROPERTY(QVariantList devices READ devices NOTIFY changed)
    Q_PROPERTY(QString accent READ accent NOTIFY changed)
public:
    explicit Backend(QObject *parent = nullptr);
    ~Backend() override;
    QString status() const { return m_status; }
    QString log() const { return m_log; }
    bool streaming() const { return m_sender.state() != QProcess::NotRunning; }
    QVariantList devices() const { return m_devices; }
    QString accent() const { return m_accent; }
    Q_INVOKABLE void scan(bool chromecast);
    Q_INVOKABLE void start(const QString &address, const QString &pin, bool audio, bool chromecast);
    Q_INVOKABLE void stop();
    static bool validAddress(const QString &address);
    static bool validPin(const QString &pin);
private:
    void appendLog(const QString &value);
    void readAccent();
    QString senderPath() const;
    QProcess m_sender;
    QProcess m_scan;
    bool m_scanCast = false;
    QVariantList m_devices;
    QString m_status;
    QString m_log;
    QString m_accent = "#FFD60A";
signals:
    void changed();
};
