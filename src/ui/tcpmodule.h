#ifndef TCPMODULE_H
#define TCPMODULE_H

#include <QWidget>
#include "modulebase.h"
#include "tcpbackend.h"
#include <QDebug>
#include <QComboBox>

namespace Ui {
class TcpModule;
}

class TcpModule : public ModuleBase
{
    Q_OBJECT

public:
    explicit TcpModule(QWidget *parent = nullptr);
    ~TcpModule();

    // ===== ModuleBase 纯虚函数 =====
    bool    open() override;
    void    close() override;
    qint64  writeData(const QByteArray &data) override;
    QString moduleName() const override { return "TCP"; }
    void    retranslateUi() override;

private slots:
    void upDataForm(bool status);
    void onOpenCloseClicked();
    void onSaveConfigClicked();
    void onLoadConfigClicked();

private:
    void setupConfigUi();
    QPushButton *bindBtn = nullptr;
    QPushButton *loadBtn = nullptr;
    QPushButton *saveBtn = nullptr;
    QComboBox *clientBox = nullptr;

    Ui::TcpModule *ui;
    TcpBackend *m_backend = nullptr;

};

#endif // TCPMODULE_H
