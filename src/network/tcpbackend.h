#ifndef TCPBACKEND_H
#define TCPBACKEND_H

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QDebug>

enum class TcpMode {Client, Server };
class TcpBackend : public QObject
{
    Q_OBJECT
public:
    explicit TcpBackend(QObject *parent = nullptr);
    ~TcpBackend();
    bool connectToHost(const QString &host, quint16 port); //客户端模式
    bool listen(quint16 port); //服务器模式
    void close();
    qint64 writeData(const QByteArray &data);
    void onNewConnection();//处理新连接
    void onConnect();//处理连接信号
    void onDisConnect();//处理断联信号

signals:
    void dataReceived(const QByteArray&data);
    void connected(); // TCP连接建立
    void disconnected(); // TCP连接断开
    void clientConnected(const QString &address); //服务器接受新客户端
    void errorOccurred(const QString &error);

private:
    QTcpSocket *m_socket = nullptr;
    QTcpServer *server = nullptr;
    TcpMode m_mode;
};

#endif // TCPBACKEND_H
