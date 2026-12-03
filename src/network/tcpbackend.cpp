#include "tcpbackend.h"

TcpBackend::TcpBackend(QObject *parent)
    : QObject{parent}
{
    server = new QTcpServer(this);
    m_socket = new QTcpSocket(this);
    connect(server,&QTcpServer::newConnection,this,&TcpBackend::onNewConnection);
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
    m_socket->connectToHost(QHostAddress(host),port);
    if(m_socket->state() == QAbstractSocket::ConnectedState){
        emit connected();
        return true;
    }
    else
    {
        emit disconnected();
        return false;
    }
}

//服务端开启
bool TcpBackend::listen(quint16 port)
{
    // 如果之前是客户端，断开 socket
    if (m_mode == TcpMode::Client) {
        m_socket->abort();
    }
    m_mode = TcpMode::Server;

    return server->listen(QHostAddress::Any, port);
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

void TcpBackend::onReadyRead()
{
    if(sender()){
        QByteArray dataGra = m_socket->readAll();
        emit dataReceived(dataGra);
    }
}

void TcpBackend::onNewConnection()
{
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
        //emit dataReceived(m_socket->readAll());
        this->onReadyRead();
    });
    connect(m_socket, &QTcpSocket::disconnected, this, &TcpBackend::disconnected);
    emit clientConnected(m_socket->peerAddress().toString());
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
