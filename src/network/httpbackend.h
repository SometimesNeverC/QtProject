#ifndef HTTPBACKEND_H
#define HTTPBACKEND_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QJsonDocument>

class HttpBackend : public QObject
{
    Q_OBJECT
    // 属性，QML绑定，NOTIFY信号通知UI刷新
    Q_PROPERTY(int statusCode READ statusCode NOTIFY statusCodeChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(QString responseBody READ responseBody NOTIFY responseBodyChanged)
    Q_PROPERTY(QString responseHeaders READ responseHeaders NOTIFY responseHeadersChanged)
    Q_PROPERTY(bool isBusy READ isBusy NOTIFY isBusyChanged)
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)
    Q_PROPERTY(QString lastUrl READ lastUrl NOTIFY urlChanged)
    Q_PROPERTY(QString lastHeader READ lastHeader NOTIFY headerChanged)

public:
    explicit HttpBackend(QObject *parent = nullptr);
    ~HttpBackend() override;

    // QML可直接调用的接口 Q_INVOKABLE
    Q_INVOKABLE void sendRequest(const QString &method,
                                 const QString &url,
                                 const QString &body,
                                 const QString &headers);
    Q_INVOKABLE void cancelRequest();
    Q_INVOKABLE void addLog(const QString &msg);
    //保存最后一次的配置
    Q_INVOKABLE void onSaveConfigClicked(const QString &url,const QString &headers);
    //加载最后一次的配置
    Q_INVOKABLE void onLoadConfigClicked();

    // getter for Q_PROPERTY
    int statusCode() const;
    QString statusText() const;
    QString responseBody() const;
    QString responseHeaders() const;
    bool isBusy() const;
    QString lastError() const;
    QString lastHeader() const;
    QString lastUrl() const;

signals:
    void statusCodeChanged(int);
    void statusTextChanged(const QString&);
    void responseBodyChanged(const QString&);
    void responseHeadersChanged(const QString&);
    void isBusyChanged(bool);
    void lastErrorChanged(const QString&);
    void logMessage(const QString&); // 输出日志给QML
    void urlChanged();
    void headerChanged();

    //显示配置成功或加载配置成功信号
    void onSave(const QString&,const QString&);
    void onLoad(const QString&,const QString&);

private slots:
    void onReplyFinished();
    void onReplyError(QNetworkReply::NetworkError err);

private:
    // 辅助函数：自动美化JSON字符串
    QString formatJsonIfNeed(const QString &raw);
    // 解析用户输入的headers字符串，转为QNetworkRequest头
    QNetworkRequest buildRequest(const QString &url, const QString &headerText);

private:
    QNetworkAccessManager* m_nam = nullptr;
    QNetworkReply* m_activeReply = nullptr;

    int m_statusCode = 0;
    QString m_statusText = "成功";
    QString m_responseBody = "";
    QString m_responseHeaders = "";
    bool m_isBusy = false;
    QString m_lastError = "失败";
    QString m_url = "http://httpbin.org/get";
    QString m_header = "Content-Type: application/json";
};

#endif // HTTPBACKEND_H
