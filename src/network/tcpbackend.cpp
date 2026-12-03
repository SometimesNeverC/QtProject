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
    bool ok = server->listen(QHostAddress::AnyIPv4,port);
    if(!ok){
        return false;
    }
    else return true;
}

//发送数据
qint64 TcpBackend::writeData(const QByteArray &data)
{
    return m_socket->write(data);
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
    if(!server->hasPendingConnections()){
        qDebug()<<"tcp服务连接失败";
        emit disconnect();
    }
    m_socket = server->nextPendingConnection();
    QString addr = m_socket->peerAddress().toString();
    emit clientConnected(addr);
    connect(m_socket,&QTcpSocket::readyRead,this,&TcpBackend::onReadyRead);
}

void TcpBackend::close()
{
    server->close();
    m_socket->close();
    emit disconnected();
}
