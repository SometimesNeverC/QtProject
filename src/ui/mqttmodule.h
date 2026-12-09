#ifndef MQTTMODULE_H
#define MQTTMODULE_H

#include <QObject>
#include <modulebase.h>
#include "mqttbackend.h"
#include <QTimer>
#include <QLineEdit>
#include <QTextEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QDateTime>

class MqttModule : public ModuleBase
{
    Q_OBJECT
public:
    explicit MqttModule(QWidget *parent = nullptr);

    // ===== ModuleBase 纯虚函数 =====
    bool    open() override;
    void    close() override;
    qint64  writeData(const QByteArray &data) override;
    QString moduleName() const override { return "MQTT"; }
    void    retranslateUi() override;


};

#endif // MQTTMODULE_H
