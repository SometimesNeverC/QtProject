#ifndef HTTPMODULE_H
#define HTTPMODULE_H

#include <QObject>
#include "modulebase.h"
#include "httpbackend.h"
#include <QQuickWidget>

class HttpModule : public ModuleBase
{
    Q_OBJECT
public:
    explicit HttpModule(QWidget *parent = nullptr);

    // ===== ModuleBase 纯虚函数 =====
    bool    open() override;
    void    close() override;
    qint64  writeData(const QByteArray &data) override;
    QString moduleName() const override { return "HTTP"; }
    void    retranslateUi() override;
    void handleHeaderData(QString data);//处理请求体
    void handleDataReceived(QString data);//处理请求头
    void handleLogMes(QString str);//处理日志信息
    void handleOnSave(QString url,QString header);
    void handleOnLoad(QString url, QString header);

signals:

private:
    void setupQmlUI();

    HttpBackend *m_backend = nullptr;
    QQuickWidget *m_quickWidget = nullptr;
};

#endif // HTTPMODULE_H
