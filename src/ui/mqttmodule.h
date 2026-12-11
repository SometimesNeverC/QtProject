#ifndef MQTTMODULE_H
#define MQTTMODULE_H

#include <QObject>
#include <modulebase.h>
#include "mqttbackend.h"
#include <QQuickWidget>
#include <QDateTime>

class MqttModule : public ModuleBase
{
    Q_OBJECT
    // ========== 暴露给 QML 的属性 ==========
    Q_PROPERTY(QString lastName READ lastName NOTIFY lastNameChanged)
    Q_PROPERTY(QString clientId READ clientId NOTIFY clientIdChanged)
    Q_PROPERTY(QString lastHost READ lastHost NOTIFY lastHostChanged)
    Q_PROPERTY(quint16 lastPort READ lastPort NOTIFY lastPortChanged)
    Q_PROPERTY(bool isBound READ isBound NOTIFY isBoundChanged)
    Q_PROPERTY(bool isSubscribe READ isSubscribe NOTIFY isSubscribeChanged)


public:
    explicit MqttModule(QWidget *parent = nullptr);

    // ===== ModuleBase 纯虚函数 =====
    bool    open() override;
    qint64  writeData(const QByteArray &data) override;
    QString moduleName() const override { return "MQTT"; }
    void    retranslateUi() override;

    // 属性 getter
    QString lastName() const;
    QString clientId() const;
    QString lastHost() const;
    quint16 lastPort() const;
    bool isBound() const;
    bool isSubscribe() const;

    // ========== QML 可直接调用的方法 ==========
    Q_INVOKABLE void openwithParams(const QString &name,
                                    const QString &cid,
                                    const QString &method,
                                    const QString &host,
                                    quint16 port,
                                    const QString &user,
                                    const QString &pwd);

    Q_INVOKABLE void close() override;

    Q_INVOKABLE void saveConfig(const QString &host,quint16 port);
    Q_INVOKABLE void loadConfig();
    Q_INVOKABLE void publishMsg(const QString &topic,
                                const QString &payload,
                                int qos);
    Q_INVOKABLE void subscribeTopic(const QString &topic, int qos);
    Q_INVOKABLE void unsubscribeTopic(const QString &topic);

    //添加日志信息，区分正文
    QString addLog(const QString &text, const QColor &color = Qt::blue);

signals:
    void lastNameChanged();
    void clientIdChanged();
    void lastHostChanged();
    void lastPortChanged();
    void isBoundChanged();
    void isSubscribeChanged();
    //接收消息信号，发给qml
    void messageRecived(const QString &topic, const QString &payload);
    void logMsg(const QString &msg);

private slots:
    // 接收 backend 信号，同步更新 module 状态、触发属性通知
    void onBackendConnectedSuccess();
    void onBackendDisconnected();
    void onBackendErrorOccur(const QString &err);
    void onBackendSubscribeAck(quint16 packetId, const QVector<quint8> &returnCodes);
    void onBackendUnsubscribeAck(quint16 packetId);


private:
    void setLastName(const QString &v);
    void setClientId(const QString &v);
    void setLastHost(const QString &v);
    void setLastPort(quint16 v);
    void setIsBound(bool v);
    void setIsSubscribed(bool v);
    //随机生成clientID
    QString generateClientId();

private:
    void setupQmlUi();
    MqttBackend *m_backend = nullptr;
    QQuickWidget *m_quickWidget = nullptr;

    QString m_lastName;
    QString m_clientId;
    QString m_lastHost = "127.0.0.1";
    quint16 m_lastPort = 1883;
    bool m_isBound = false;
    bool m_isSubscribe = false;
};

#endif // MQTTMODULE_H
