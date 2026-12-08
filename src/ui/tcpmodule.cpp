#include "tcpmodule.h"
#include "ui_tcpmodule.h"
#include "settingsmanager.h"

TcpModule::TcpModule(QWidget *parent)
    : ModuleBase(parent)
    , ui(new Ui::TcpModule)
{
    m_backend = new TcpBackend(this);
    //加载界面
    setupConfigUi();

    //backend信号
    connect(m_backend,&TcpBackend::dataReceived,this,&TcpModule::appendRxData);
    connect(ui->comboBox,&QComboBox::currentTextChanged,this,[this](){
        upDataForm(m_isOpen);
    });
    connect(m_backend,&TcpBackend::connected,this,&TcpModule::open);
    connect(m_backend,&TcpBackend::clientConnected,this,[this](){
        upDataForm(m_isOpen);
    });
    connect(m_backend,&TcpBackend::disconnected,this,[this](){
        close();
    });
}

TcpModule::~TcpModule()
{
    delete ui;

}

void TcpModule::setupConfigUi()
{
    auto *panel = new QWidget();
    ui->setupUi(panel);
    bindBtn = ui->bindBtn;
    loadBtn = ui->loadBtn;
    saveBtn = ui->saveBtn;
    clientBox = ui->clientBox;

    m_configLayout->addWidget(panel);

    //将操作按钮提取出来
    bindBtn->setParent(this);
    loadBtn->setParent(this);
    saveBtn->setParent(this);
    clientBox->setParent(this);
    m_actionLayout->addWidget(bindBtn);
    m_actionLayout->addWidget(loadBtn);
    m_actionLayout->addWidget(saveBtn);
    m_actionLayout->addWidget(clientBox);
    m_actionLayout->addStretch();
    upDataForm(false);

    //加载上一次的配置
    auto *s = SettingsManager::instance();
    if(!s->lastTcpIp().isEmpty()){
        ui->IP_lineEdit->setText(s->lastTcpIp());
    }
    if(s->lastTcpPort() > 0)
        ui->PORT_lineEdit->setText(QString::number(s->lastTcpPort()));


    //填充combox
    ui->comboBox->addItem(tr("TCP Client"));
    ui->comboBox->addItem(tr("TCP Server"));
    //连接按钮信号与槽
    connect(bindBtn,&QPushButton::clicked,this,&TcpModule::onOpenCloseClicked);
    connect(saveBtn,&QPushButton::clicked,this,&TcpModule::onSaveConfigClicked);
    connect(loadBtn,&QPushButton::clicked,this,&TcpModule::onLoadConfigClicked);
}

bool TcpModule::open()
{
    if (m_isOpen)
        return true;

    if (!m_backend)
        return false;

    int idx = ui->comboBox->currentIndex();
    QString host = ui->IP_lineEdit->text();
    quint16 port = static_cast<quint16>(ui->PORT_lineEdit->text().toUInt());
    //qDebug() << idx << host << port;
    bool ok = false;
    if (idx) {
        ok = m_backend->listen(port);
    } else {
        ok = m_backend->connectToHost(host, port);
    }

    qDebug() << ok;
    if (!ok) return false;

    m_isOpen = true;
    upDataForm(true);
    setUiEnabled(false);

    //保存最后使用的配置
    QString Ip = ui->IP_lineEdit->text();
    quint16 Port = ui->PORT_lineEdit->text().toUInt();
    auto *s = SettingsManager::instance();
    s->setLastTcpIp(Ip);
    s->setLastTcpPort(Port);

    return ok;
}

void TcpModule::close()
{
    if(!m_isOpen) return;
    m_backend->close();
    m_isOpen = false;
    setUiEnabled(true);
    appendLog(tr("disconnected"), QColor(0xFF8C00));
    upDataForm(false);
}

qint64 TcpModule::writeData(const QByteArray &data)
{
    return m_backend->writeData(data);
}

void TcpModule::retranslateUi()
{
    ModuleBase::retranslateUi();
}

void TcpModule::upDataForm(bool status)
{
    bool isServer = (ui->comboBox->currentText() == "TCP Server");

    // 服务端才显示 clientBox，客户端隐藏
    clientBox->setVisible(isServer);

    if (isServer) {
        if (clientBox->count() == 0) {
            clientBox->addItem("ALL");
        }
    }
    if(status){
        bindBtn->setText("close");
        bindBtn->setStyleSheet(R"(
            QPushButton {
                font-weight: bold;
                color: white;
                background-color: #e53935;
                border-radius: 10px;
                padding: 6px 12px;
            }
        )");
        m_statusLabel->setText(tr("● Connected"));
        m_statusLabel->setStyleSheet("QLabel { color: #00AA55; font-weight: bold; }");
        appendLog(tr("Connected"), Qt::green);
        m_sendBtn->setEnabled(true);
    }
    else
    {
        bindBtn->setText("open");
        bindBtn->setStyleSheet(R"(
            QPushButton {
                font-weight: bold;
                color: white;
                background-color: #1e88e5;
                border-radius: 10px;
                padding: 6px 12px;
            }
        )");
        m_statusLabel->setText(tr("Not connected"));
        m_statusLabel->setStyleSheet("QLabel { color: #888; font-weight: bold; }");
        m_sendBtn->setEnabled(false);
    }
    bindBtn->setEnabled(true);
}


void TcpModule::onOpenCloseClicked()
{
    if(m_isOpen)
        close();
    else open();
}

void TcpModule::onSaveConfigClicked()
{
    QString Ip = ui->IP_lineEdit->text();
    quint16 Port = ui->PORT_lineEdit->text().toUInt();
    if(Ip.isEmpty() || !Port) return ;
    auto *s = SettingsManager::instance();
    s->setLastTcpIp(Ip);
    s->setLastTcpPort(Port);
    appendLog(tr("Configuration saved: %1 %2").arg(Ip,Port), QColor(0x00AA55));
}

void TcpModule::onLoadConfigClicked()
{
    auto *s = SettingsManager::instance();
    QString Ip = s->lastTcpIp();
    quint16 Port = s->lastTcpPort();
    if(Ip.isEmpty() || !Port) return;
    ui->IP_lineEdit->setText(Ip);
    ui->PORT_lineEdit->setText(QString::number(Port));
    appendLog(tr("Configuration loaded: %1 %2").arg(Ip,Port), QColor(0x0078D4));
}