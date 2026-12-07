#include "tcpbackend.h"

TcpBackend::TcpBackend(QObject *parent)
    : QObject{parent}
{
    server = new QTcpServer(this);
    m_socket = new QTcpSocket(this);

    connect(server,&QTcpServer::newConnection,this,&TcpBackend::onNewConnection);
    connect(m_socket, &QTcpSocket::connected, this, [this](){
        onConnect();
    });
    connect(m_socket, &QTcpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError err){
        qDebug() << "socket error:" << err << m_socket->errorString();
        emit errorOccurred(m_socket->errorString());
    });
    connect(m_socket, &QTcpSocket::disconnected, [this](){
        onDisConnect();
    });
}

TcpBackend::~TcpBackend()
{
    close();
}

//客户端连接
bool TcpBackend::connectToHost(const QString &host, quint16 port)
{
    if(m_mode == TcpMode::Server){
        server->close();
    }
    m_mode = TcpMode::Client;
    if(host.isEmpty() || !port)
    {
        return false;
    }
    m_socket->abort();
    m_socket->connectToHost(QHostAddress(host),port);
    return true;
}

//服务端开启
bool TcpBackend::listen(quint16 port)
{
    // 如果之前是客户端，断开 socket
    if (m_mode == TcpMode::Client) {
        m_socket->abort();
    }
    m_mode = TcpMode::Server;
    return server->listen(QHostAddress::AnyIPv4, port);
}

//发送数据
qint64 TcpBackend::writeData(const QByteArray &data)
{
    if(m_mode == TcpMode::Client || m_mode == TcpMode::Server)
    {
        if (m_socket && m_socket->isOpen()) {
            return m_socket->write(data);
        }
    }
    return -1;
}

void TcpBackend::onNewConnection()
{
    qDebug() << "新连接";
    if (m_mode != TcpMode::Server)
        return;

    QTcpSocket *newClient = server->nextPendingConnection();
    if (!newClient)
        return;

    // 已有客户端，先断开旧的
    if (m_socket) {
        m_socket->disconnectFromHost();
        m_socket->deleteLater();
    }
    m_socket = newClient;

    connect(m_socket, &QTcpSocket::readyRead, this, [this](){
        emit dataReceived(m_socket->readAll());
    });

    emit clientConnected(m_socket->peerAddress().toString());
}

void TcpBackend::onConnect()
{
    connect(m_socket, &QTcpSocket::readyRead, this, [this](){
        emit dataReceived(m_socket->readAll());
    });
    emit connected();
}

void TcpBackend::onDisConnect()
{
    emit disconnected();
}

void TcpBackend::close()
{
    if (m_mode == TcpMode::Client) {
        //立即关闭socket
        m_socket->abort(); 
    } else if (m_mode == TcpMode::Server) {
        server->close();
        if (m_socket)
            m_socket->abort();   
    }
}
