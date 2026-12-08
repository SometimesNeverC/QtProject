#include "httpmodule.h"
#include "thememanager.h"
#include <QVBoxLayout>
#include <QQmlContext>
#include <QQuickItem>
#include <QDebug>

HttpModule::HttpModule(QWidget *parent)
    : ModuleBase{parent}
{
    Q_INIT_RESOURCE(http);

    m_backend = new HttpBackend(this);
    // 隐藏 ModuleBase 的配置区（改用 QML 配置面板）
    m_configGroupBox->hide();
    // 加载 QML 配置界面
    setupQmlUI();

    //链接信号与槽
    connect(m_backend,&HttpBackend::responseHeadersChanged,this,&HttpModule::handleHeaderData);
    connect(m_backend,&HttpBackend::responseBodyChanged,this,&HttpModule::handleDataReceived);
    connect(m_backend,&HttpBackend::logMessage,this,&HttpModule::handleLogMes);
    connect(m_backend,&HttpBackend::onSave,this,&HttpModule::handleOnSave);
    connect(m_backend,&HttpBackend::onLoad,this,&HttpModule::handleOnLoad);
}

void HttpModule::setupQmlUI()
{
    m_quickWidget = new QQuickWidget(this);
    m_quickWidget->setResizeMode(QQuickWidget::SizeRootObjectToView);
    m_quickWidget->setFixedHeight(250);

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
                root->setProperty("httpBackend", QVariant::fromValue(m_backend));
                root->setProperty("module", QVariant::fromValue(this));
                root->setProperty("nightMode", ThemeManager::instance()->currentTheme() == ThemeManager::Night);
                qDebug() << "set root prop ok, httpBackend:" << m_backend;
            }
        }
    });

    m_quickWidget->setSource(QUrl("qrc:/qml/HttpUI.qml"));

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

bool HttpModule::open()
{
    return true;
}

void HttpModule::close()
{

    m_backend->cancelRequest();
}

qint64 HttpModule::writeData(const QByteArray &data)
{
    Q_UNUSED(data);
    return -1;
}

void HttpModule::retranslateUi()
{
    ModuleBase::retranslateUi();
    // 多语言可以在这里通知 QML 刷新文本
}

void HttpModule::handleHeaderData(QString data)
{
    appendLog(tr("响应头"),QColor(0xffaaff));
    appendRxData(data.toLocal8Bit());
}

void HttpModule::handleDataReceived(QString data)
{
    appendLog(tr("响应体"),QColor(0x00aaff));
    appendRxData(data.toLocal8Bit());
}

void HttpModule::handleLogMes(QString str)
{
    appendLog("消息提示" + str,QColor(0xFF8C00));
}

void HttpModule::handleOnSave(QString url, QString header)
{
    appendLog(tr("Configuration saved: %1 %2").arg(url,header), QColor(0x00AA55));
}

void HttpModule::handleOnLoad(QString url, QString header)
{
    appendLog(tr("Configuration saved: %1 %2").arg(url,header), QColor(0x00AA55));
}
