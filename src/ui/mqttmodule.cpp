#include "mqttmodule.h"
#include "thememanager.h"
#include <QVBoxLayout>
#include <QQmlContext>
#include <QQuickItem>
#include <QRandomGenerator>

MqttModule::MqttModule(QWidget *parent):ModuleBase{parent}
{
    // 注册 mqtt.qrc 中的 QML 资源
    Q_INIT_RESOURCE(mqtt);

    m_backend = new MqttBackend(this);

    // 隐藏 ModuleBase 的配置区（改用 QML 配置面板）
    m_configGroupBox->hide();
    m_rxGroupBox->hide();
    m_txGroupBox->hide();
    m_sendBtn->hide();
    m_clearRxBtn->hide();
    m_clearTxBtn->hide();
    //生成随机ClientID
    m_clientId = generateClientId();
    // 加载 QML 配置界面
    setupQmlUi();

    connect(m_backend,&MqttBackend::connectedSuccess,this,&MqttModule::onBackendConnectedSuccess);
    connect(m_backend,&MqttBackend::disconnected,this,&MqttModule::onBackendDisconnected);
    connect(m_backend,&MqttBackend::errorOccur,this,&MqttModule::onBackendErrorOccur);
    connect(m_backend, &MqttBackend::messageReceived, this, [this](const QString &topic, const QByteArray &payload){
        emit messageArrived(topic, QString::fromUtf8(payload));
    });
}
//初始化界面
void MqttModule::setupQmlUi()
{
    m_quickWidget = new QQuickWidget(this);
    m_quickWidget->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_quickWidget->setFixedHeight(800);

    // 检查 QML 加载错误
    if (m_quickWidget->status() == QQuickWidget::Error) {
        for (const auto &err : m_quickWidget->errors())
            qWarning() << "HTTP QML Error:" << err.toString();
    }

    // 向 QML 暴露 C++ 对象
    connect(m_quickWidget, &QQuickWidget::statusChanged, this, [this](QQuickWidget::Status s) {
        if (s == QQuickWidget::Ready) {
            QQuickItem *root = m_quickWidget->rootObject();
            if (root) {
                root->setProperty("mqttBackend", QVariant::fromValue(m_backend));
                root->setProperty("module", QVariant::fromValue(this));
                root->setProperty("nightMode", ThemeManager::instance()->currentTheme() == ThemeManager::Night);
                // qDebug() << "set root prop ok, httpBackend:" << m_backend;
            }
        }
    });

    m_quickWidget->setSource(QUrl("qrc:/qml/MqttUI.qml"));

    // 主题切换时同步通知 QML
    connect(ThemeManager::instance(), &ThemeManager::themeChanged, this,
            [this](ThemeManager::Theme t) {
                QQuickItem *ctx = m_quickWidget->rootObject();
                if (ctx) {
                    ctx->setProperty("nightMode",
                                     t == ThemeManager::Night);
                }
            });

    // 将 QQuickWidget 插入 ModuleBase 的配置区位置
    // 使用 insertWidget 放到 m_configGroupBox 前面
    auto *mainLayout = qobject_cast<QVBoxLayout *>(this->layout());
    if (mainLayout) {
        mainLayout->insertWidget(0, m_quickWidget);
    }
}
//开始连接
void MqttModule::openwithParams(const QString &name,
                                const QString &cid,
                                const QString &method,
                                const QString &host,
                                quint16 port,
                                const QString &user,
                                const QString &pwd)
{
    Q_UNUSED(method);
    if (!m_backend || name.isEmpty() || cid.isEmpty() || host.isEmpty() || !port)
        return;

    setLastName(name);
    setClientId(cid);
    setLastHost(host);
    setLastPort(port);

    m_backend->connectToServer(host, port, cid, user, pwd, 60);
}
//关闭连接
void MqttModule::close()
{
    if (m_backend)
    {
        m_backend->disconnectFromServer();
    }
}
//保存配置信息
void MqttModule::saveConfig(const QString &cid,
                            const QString &host,
                            quint16 port)
{

}
//加载配置信息
void MqttModule::loadConfig()
{

}
//随机生成ClientId函数
QString MqttModule::generateClientId()
{
    const QString chars = "0123456789"
                          "abcdefghijklmnopqrstuvwxyz"
                          "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
    const int len = 12; // 随机串长度，总长度不要超 23
    QString prefix = "mqtt_";
    QString randStr;

    for (int i = 0; i < len; ++i)
    {
        quint32 idx = QRandomGenerator::global()->bounded(chars.size());
        randStr.append(chars.at(idx));
    }
    return prefix + randStr;
}
//响应后端信号
void MqttModule::onBackendConnectedSuccess()
{
    setIsBound(true);
}

void MqttModule::onBackendDisconnected()
{
    setIsBound(false);
}

void MqttModule::onBackendErrorOccur(const QString &err)
{
    //Q_UNUSED(err);
    qDebug() << err;
}

void MqttModule::publishMsg(const QString &topic, const QString &payload, int qos)
{
    if (!m_backend || !m_isBound)
        return;
    m_backend->publish(topic, payload.toUtf8(), static_cast<quint8>(qos));
}

void MqttModule::subscribeTopic(const QString &topic, int qos)
{
    if (!m_backend || !m_isBound || topic.trimmed().isEmpty())
        return;
    qDebug() << "订阅";
    m_backend->subscribe(topic, static_cast<quint8>(qos));
}

void MqttModule::unsubscribeTopic(const QString &topic)
{
    if (!m_backend || !m_isBound || topic.trimmed().isEmpty())
        return;
    m_backend->unsubscribe(topic);
}

bool MqttModule::open()
{
    return true;
}

qint64 MqttModule::writeData(const QByteArray &data)
{
    return -1;
}

void MqttModule::retranslateUi()
{

}

void MqttModule::setLastName(const QString &v)
{
    if (m_lastName != v)
    {
        m_lastName = v;
        emit lastNameChanged();
    }
}

void MqttModule::setClientId(const QString &v)
{
    if (m_clientId != v)
    {
        m_clientId = v;
        emit clientIdChanged();
    }
}

void MqttModule::setLastHost(const QString &v)
{
    if (m_lastHost != v)
    {
        m_lastHost = v;
        emit lastHostChanged();
    }
}

void MqttModule::setLastPort(quint16 v)
{
    if (m_lastPort != v)
    {
        m_lastPort = v;
        emit lastPortChanged();
    }
}

void MqttModule::setIsBound(bool v)
{
    if (m_isBound != v)
    {
        m_isBound = v;
        emit isBoundChanged();
    }
}
//getter接口
QString MqttModule::lastName() const{return m_lastName;}
QString MqttModule::clientId() const{return m_clientId;}
QString MqttModule::lastHost() const{return m_lastHost;}
quint16 MqttModule::lastPort() const{return m_lastPort;}
bool MqttModule::isBound() const{return m_isBound;}
bool MqttModule::isSubscribe() const{ return m_isSubscribe;}

