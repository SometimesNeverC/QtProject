#include "tcpmodule.h"
#include "ui_tcpmodule.h"

TcpModule::TcpModule(QWidget *parent)
    : ModuleBase(parent)
    , ui(new Ui::TcpModule)
{
    m_backend = new TcpBackend(this);
    setupConfigUi();
}

TcpModule::~TcpModule()
{
    delete ui;
}

void TcpModule::setupConfigUi()
{
    auto *panel = new QWidget();
    Ui::TcpModule ui;
    ui.setupUi(panel);
    bindBtn = ui.bindBtn;
    loadBtn = ui.loadBtn;
    saveBtn = ui.saveBtn;

    m_configLayout->addWidget(panel);

    //将操作按钮提取出来
    bindBtn->setParent(this);
    loadBtn->setParent(this);
    saveBtn->setParent(this);
    m_actionLayout->addWidget(bindBtn);
    m_actionLayout->addWidget(loadBtn);
    m_actionLayout->addWidget(saveBtn);
    m_actionLayout->addStretch();

    //填充combox
    ui.comboBox->addItem(tr("TCP Client"));
    ui.comboBox->addItem(tr("TCP Server"));

}

bool TcpModule::open()
{
    return true;
}

void TcpModule::close()
{
    qDebug() << "111";

}

qint64 TcpModule::writeData(const QByteArray &data)
{
    return 1;
}

void TcpModule::retranslateUi()
{
    ModuleBase::retranslateUi();
}
