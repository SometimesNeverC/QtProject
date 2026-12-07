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
    void handleHeaderData(QString data);
    void handleDataReceived(QString data);


signals:

private:
    void setupQmlUI();

    HttpBackend *m_backend = nullptr;
    QQuickWidget *m_quickWidget = nullptr;
};

#endif // HTTPMODULE_H
