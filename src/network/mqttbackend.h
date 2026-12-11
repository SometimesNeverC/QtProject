#ifndef MQTTBACKEND_H
#define MQTTBACKEND_H

#include <QObject>
#include <QTimer>
#include <QTcpSocket>
#include <QDebug>

class MqttBackend : public QObject
{
    Q_OBJECT
public:
    explicit MqttBackend(QObject *parent = nullptr);

    // 连接/断开Broker的槽函数
    void connectToServer(const QString &host, quint16 port,
                         const QString &clientId,
                         const QString &username,
                         const QString &password,
                         quint16 keepAliveSeconds);
    void publish(const QString &topic,
                 const QByteArray &payload,
                 quint8 qos, bool retain = false);
    void subscribe(const QString &topic, quint8 qos);
    void unsubscribe(const QString &topic);
    void disconnectFromServer();
    //报文构造函数
    QByteArray buildConnectPacket(const QString &clientId,
                              const QString &username,
                              const QString &password,
                              quint16 keepAliveSeconds);
    QByteArray buildPublishPacket(const QString &topic,
                                  const QByteArray &payload,
                                  quint8 qos,
                                  bool retain,
                                  quint16 packetId);
    QByteArray buildSubscribePacket(const QString &topic,
                                    quint8 qos, quint16 packetId);
    QByteArray buildPingReqPacket();
    QByteArray buildDisconnectPacket();
    QByteArray buildUnSubscribePacket(const QString &topic, quint16 packetId);

signals:
    // 对外通知，给上层 MqttModule 绑定
    void connectedSuccess();
    void disconnected();
    void messageArrived(const QString &topic,
                        const QByteArray &payload, quint8 qos);
    void pubAckReceived(quint16 packetId);
    void subscribeAck(quint16 packetId, const QVector<quint8> &returnCodes);
    void unsubscribeAck(quint16 packetId);
    void errorOccur(const QString &errMsg);

private slots:
    void onReadyRead();
    void onSocketConnected();
    void onSocketDisconnected();
    void onSocketError(QAbstractSocket::SocketError err);
    void onHeartbeatTimeout();

private:
    // 核心：粘包 + 变长剩余长度编解码
    void processRecvBuffer();
    std::pair<quint32, int> decodeRemainingLength(const QByteArray &data,
                                                  int startPos);
    int encodeRemainingLength(QByteArray &out, quint32 len);

    // pending 表：跟踪等待应答的包
    struct PendingPub
    {
        quint16 pktId;
        QString topic;
        QByteArray payload;
        quint8 qos;
    };
    QMap<quint16, PendingPub> pendingPublish;
    QMap<quint16, QString> pendingSubscribe;

    // 一条完整报文解析完成后进入这里
    void handlePacket(const QByteArray &packet);

private:
    QTcpSocket *socket = nullptr;
    QTimer *heartbeatTimer = nullptr;
    QByteArray recvBuffer;   // 粘包缓冲区，持续累积 TCP 字节流

    bool connected = false;
    quint16 keepAlive = 0;
    quint16 nextPacketId = 1;

    QString m_clientId;
    QString m_username;
    QString m_password;
};

#endif // MQTTBACKEND_H
