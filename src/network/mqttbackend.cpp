#include "mqttbackend.h"

MqttBackend::MqttBackend(QObject *parent)
    : QObject{parent}
{
    socket = new QTcpSocket(this);
    heartbeatTimer = new QTimer(this);
    heartbeatTimer->setSingleShot(false);

    //连接信号与槽
    connect(socket, &QTcpSocket::readyRead, this, &MqttBackend::onReadyRead);
    connect(socket, &QTcpSocket::connected, this, &MqttBackend::onSocketConnected);
    connect(socket, &QTcpSocket::disconnected, this, &MqttBackend::onSocketDisconnected);
    connect(socket, &QTcpSocket::errorOccurred, this, &MqttBackend::onSocketError);
    connect(heartbeatTimer, &QTimer::timeout, this, &MqttBackend::onHeartbeatTimeout);
}

void MqttBackend::connectToServer(const QString &host, quint16 port,
                                  const QString &clientId,
                                  const QString &username,
                                  const QString &password,
                                  quint16 keepAliveSeconds)
{
    if(socket->state() != QTcpSocket::UnconnectedState){
        emit errorOccur("Socket 已经连接或正在连接");
        return;
    }
    m_clientId = clientId;
    m_username = username;
    m_password = password;
    keepAlive = keepAliveSeconds;
    socket->connectToHost(host,port);
}

void MqttBackend::publish(const QString &topic,
                          const QByteArray &payload,
                          quint8 qos, bool retain)
{
    if(!connected){
        emit errorOccur("未连接，无法发布消息");
        return;
    }
    quint16 pid = 0;
    if (qos >= 1)
    {
        pid = nextPacketId++;
        if (nextPacketId == 0) nextPacketId = 1;
    }
    QByteArray pkt = buildPublishPacket(topic, payload, qos, retain, pid);
    // qDebug() << "write ret:" << socket->write(pkt);
    socket->write(pkt);
}

void MqttBackend::subscribe(const QString &topic, quint8 qos)
{
    if (!connected)
    {
        emit errorOccur("未连接，无法订阅");
        return;
    }
    quint16 pid = nextPacketId++;
    if (nextPacketId == 0) nextPacketId = 1;
    QByteArray pkt = buildSubscribePacket(topic, qos, pid);
    qDebug() << "订阅" + pkt ;
    socket->write(pkt);
}

void MqttBackend::unsubscribe(const QString &topic)
{
    if (!connected)
    {
        emit errorOccur("未连接，无法取消订阅");
        return;
    }
    if (topic.trimmed().isEmpty())
    {
        emit errorOccur("取消订阅主题不能为空");
        return;
    }

    quint16 pid = nextPacketId++;
    if (nextPacketId == 0)
        nextPacketId = 1;

    QByteArray pkt = buildUnSubscribePacket(topic, pid);
    qDebug() << "unsubscribe pkt:" << pkt.toHex(' ');
    socket->write(pkt);
}

void MqttBackend::disconnectFromServer()
{
    heartbeatTimer->stop();
    if (connected)
    {
        QByteArray pkt = buildDisconnectPacket();
        socket->write(pkt);
    }
    socket->disconnectFromHost();
    connected = false;
}

QByteArray MqttBackend::buildConnectPacket(const QString &clientId,
                                           const QString &username,
                                           const QString &password,
                                           quint16 keepAliveSeconds)
{
    QByteArray packet;
    //协议名“Mqtt”（固定）
    //字符串长度(2字节大端)
    packet.append(static_cast<char>(0x00));
    packet.append(static_cast<char>(0x04));
    packet.append("MQTT");
    //Mqtt3.1.1
    packet.append(static_cast<char>(0x04));

    //连接标志(1字节)
    // bit7: User Name Flag
    // bit6: Password Flag
    // bit5: Will Retain
    // bit4-3: Will QoS
    // bit2: Will Flag
    // bit1: Clean Session
    // bit0: Reserved(0)
    quint8 connectFlag = 0x02; //clean session
    if(!username.isEmpty()) connectFlag |= 0x80;
    if(!password.isEmpty()) connectFlag |= 0x40;
    packet.append(connectFlag);

    //keep Alive
    packet.append((keepAliveSeconds >> 8) & 0xff);
    packet.append(keepAliveSeconds & 0xff);

    // ===载荷:ClientID +可选字段===
    QByteArray id = clientId.toUtf8();
    packet.append((char)(id.size() >> 8));
    packet.append((char)(id.size() & 0xFF));
    packet.append(id);

    if (!username.isEmpty())
    {
        QByteArray u = username.toUtf8();
        packet.append((char)(u.size() >> 8));
        packet.append((char)(u.size() & 0xFF));
        packet.append(u);
    }
    if (!password.isEmpty())
    {
        QByteArray p = password.toUtf8();
        packet.append((char)(p.size() >> 8));
        packet.append((char)(p.size() & 0xFF));
        packet.append(p);
    }

    QByteArray result;
    result.append(0x10); // CONNECT报文类型
    encodeRemainingLength(result, packet.size()); //追加剩余长度
    result.append(packet); //追加可变头＋有效负载
    return result;
}

QByteArray MqttBackend::buildPublishPacket(const QString &topic,
                                           const QByteArray &payload,
                                           quint8 qos, bool retain,
                                           quint16 packetId)
{
    QByteArray varHead;
    QByteArray topicBuf = topic.toUtf8();
    varHead.append((char)(topicBuf.size() >> 8));
    varHead.append((char)(topicBuf.size() & 0xFF));
    varHead.append(topicBuf);

    if (qos >= 1)
    {
        varHead.append((char)(packetId >> 8));
        varHead.append((char)(packetId & 0xFF));
    }

    QByteArray fixed;
    quint8 firstByte = 0x30;
    firstByte |= (retain ? 0x01 : 0x00);
    firstByte |= ((qos & 0x03) << 1);
    fixed.append(static_cast<char>(firstByte));

    quint32 remLen = varHead.size() + payload.size();
    encodeRemainingLength(fixed, remLen);

    fixed.append(varHead);
    fixed.append(payload);
    return fixed;
}

QByteArray MqttBackend::buildSubscribePacket(const QString &topic,
                                             quint8 qos, quint16 packetId)
{
    QByteArray varHead;
    varHead.append((char)(packetId >> 8));
    varHead.append((char)(packetId & 0xFF));

    QByteArray topicBuf = topic.toUtf8();
    varHead.append((char)(topicBuf.size() >> 8));
    varHead.append((char)(topicBuf.size() & 0xFF));
    varHead.append(topicBuf);
    varHead.append(static_cast<char>(qos & 0x03));

    QByteArray pkt;
    pkt.append(static_cast<char>(0x82)); // SUBSCRIBE
    encodeRemainingLength(pkt, varHead.size());
    pkt.append(varHead);
    return pkt;
}

QByteArray MqttBackend::buildPingReqPacket()
{
    QByteArray pkt;
    pkt.append(static_cast<char>(0xC0));
    encodeRemainingLength(pkt, 0);
    return pkt;
}

QByteArray MqttBackend::buildDisconnectPacket()
{
    QByteArray pkt;
    pkt.append(static_cast<char>(0xE0));
    encodeRemainingLength(pkt, 0);
    return pkt;
}

QByteArray MqttBackend::buildUnSubscribePacket(const QString &topic, quint16 packetId)
{
    QByteArray var;
    // 可变头：报文 ID
    var.append(static_cast<char>(packetId >> 8));
    var.append(static_cast<char>(packetId & 0xFF));

    // 载荷：主题（大端长度 + 主题 utf8）
    QByteArray topicBuf = topic.toUtf8();
    var.append(static_cast<char>(topicBuf.size() >> 8));
    var.append(static_cast<char>(topicBuf.size() & 0xFF));
    var.append(topicBuf);

    QByteArray pkt;
    pkt.append(static_cast<char>(0xA2)); // 固定头：UNSUBSCRIBE，保留位固定 0010
    encodeRemainingLength(pkt, var.size());
    pkt.append(var);
    return pkt;
}

std::pair<quint32, int> MqttBackend::decodeRemainingLength(const QByteArray &data, int startPos)
{
    quint32 value = 0;
    int shift = 0;
    int idx = startPos;
    while (idx < data.size() && shift <= 21)
    {
        quint8 b = static_cast<quint8>(data.at(idx));
        value |= (static_cast<quint32>(b & 0x7F) << shift);
        ++idx;
        if ((b & 0x80) == 0)
            return {value, idx - startPos};
        shift += 7;
    }
    return {0, 0};
}

int MqttBackend::encodeRemainingLength(QByteArray &out, quint32 len)
{
    int cnt = 0;
    do
    {
        //每字节低 7 bit 存数值；最高 bit（0x80）是 “还有后续字节” 标记
        quint8 byte = len % 128;
        len /= 128;
        if (len > 0)
            byte |= 0x80;
        out.append(static_cast<char>(byte));
        cnt++;
    } while (len > 0 && cnt < 4);
    return cnt;
}

void MqttBackend::onReadyRead()
{
    recvBuffer.append(socket->readAll());
    processRecvBuffer();
}

void MqttBackend::processRecvBuffer()
{
    while (recvBuffer.size() >= 2)
    {
        auto [remLen, lenBytes] = decodeRemainingLength(recvBuffer, 1);
        if (lenBytes == 0)
            return;

        quint32 totalPktLen = 1 + lenBytes + remLen;
        if (static_cast<quint32>(recvBuffer.size()) < totalPktLen)
            return;

        QByteArray pkt = recvBuffer.left(totalPktLen);
        recvBuffer.remove(0, totalPktLen);
        handlePacket(pkt);
    }
}

void MqttBackend::handlePacket(const QByteArray &packet)
{
    if (packet.isEmpty())
        return;

    quint8 first = static_cast<quint8>(packet[0]);
    quint8 type = first & 0xF0;
    qDebug() << "280type " << QString::number(type,16);

    if (type == 0x20) // CONNACK
    {
        if (packet.size() < 4)
            return;
        quint8 retCode = static_cast<quint8>(packet[3]);
        if (retCode == 0)
        {
            connected = true;
            heartbeatTimer->start(keepAlive * 1000);
            emit connectedSuccess();
        }
        else
        {
            emit errorOccur(QString("CONNACK 拒绝，返回码：%1").arg(retCode));
        }
    }
    else if (type == 0x30) // PUBLISH
    {
        int pos = 1;
        auto [remLen, lenBytes] = decodeRemainingLength(packet, pos);
        pos += lenBytes;

        // 剩余长度 + 当前位置不能越界
        if (pos + remLen > packet.size())
            return;

        if (pos + 2 > packet.size())
            return;
        quint16 topicLen = (static_cast<quint8>(packet[pos]) << 8) | static_cast<quint8>(packet[pos+1]);
        pos += 2;

        if (pos + topicLen > packet.size())
            return;
        QString topic = QString::fromUtf8(packet.mid(pos, topicLen));
        pos += topicLen;

        quint8 qos = (first >> 1) & 0x03;
        quint16 pktId = 0;
        if (qos >= 1)
        {
            if (pos + 2 > packet.size())
                return;
            pktId = (static_cast<quint8>(packet[pos]) << 8) | static_cast<quint8>(packet[pos+1]);
            pos += 2;
        }
        Q_UNUSED(pktId);
        QByteArray payload = packet.mid(pos);
        emit messageArrived(topic, payload, qos);
    }
    else if (type == 0x40) // PUBACK QoS1应答
    {
        int pos = 1;
        auto [remLen, lenBytes] = decodeRemainingLength(packet, pos);
        pos += lenBytes;
        if (remLen != 2 || pos + 2 > packet.size())
            return;
        quint16 pktId = (static_cast<quint8>(packet[pos]) << 8) | static_cast<quint8>(packet[pos+1]);
        emit pubAckReceived(pktId);
    }
    else if (type == 0x90) // SUBACK
    {
        int pos = 1;
        auto [remLen, lenBytes] = decodeRemainingLength(packet, pos);
        pos += lenBytes;
        int end = pos + remLen;
        if (end > packet.size() || remLen < 3)
            return;

        quint16 pktId = (static_cast<quint8>(packet[pos]) << 8) | static_cast<quint8>(packet[pos+1]);
        pos += 2;

        QVector<quint8> codes;
        while (pos < end)
        {
            codes.append(static_cast<quint8>(packet[pos]));
            pos++;
        }
        emit subscribeAck(pktId, codes);
    }
    else if (type == 0xB0) // UNSUBACK 取消订阅应答
    {
        int pos = 1;
        auto [remLen, lenBytes] = decodeRemainingLength(packet, pos);
        pos += lenBytes;
        if (remLen != 2 || pos + 2 > packet.size())
            return;
        quint16 pktId = (static_cast<quint8>(packet[pos]) << 8) | static_cast<quint8>(packet[pos+1]);
        emit unsubscribeAck(pktId);
    }
    else if (type == 0xD0) // PINGRESP
    {
        heartbeatTimer->start(keepAlive * 1000);
    }
}

void MqttBackend::onSocketConnected()
{
    qDebug() << "backend Connect";
    QByteArray pkt = buildConnectPacket(m_clientId,
                                        m_username,
                                        m_password,
                                        keepAlive);
    socket->write(pkt);
}

void MqttBackend::onSocketDisconnected()
{
    heartbeatTimer->stop();
    connected = false;
    emit disconnected();
}

void MqttBackend::onSocketError(QAbstractSocket::SocketError err)
{
    Q_UNUSED(err);
    emit errorOccur(socket->errorString());
}

void MqttBackend::onHeartbeatTimeout()
{
    if (!connected)
    {
        heartbeatTimer->stop();
        return;
    }
    // 发送 PINGREQ
    socket->write(buildPingReqPacket());
    // 简单策略：发完 PINGREQ 后，下一次超时还没收到 PINGRESP 就断开
    // 进阶方案：单独一个 pingRespWait 标记
}
