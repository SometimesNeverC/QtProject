#include "HttpBackend.h"
#include <QUrl>
#include <QUrlQuery>
#include <QByteArray>
#include <QVariant>
#include <QDebug>
#include "settingsmanager.h"

HttpBackend::HttpBackend(QObject *parent)
    : QObject(parent)
{
    m_nam = new QNetworkAccessManager(this);

    auto *s = SettingsManager::instance();
    QString url = s->lastHttpUrl();
    QString header = s->lastHttpHeaders();
    if(!url.isEmpty()) m_url = url;
    if(!header.isEmpty()) m_header = header;
}

HttpBackend::~HttpBackend()
{
    cancelRequest();
}

QNetworkRequest HttpBackend::buildRequest(const QString &url, const QString &headerText)
{
    QString realUrl = url.trimmed();
    // 如果没有http开头自动补全 http://
    if(!realUrl.startsWith("http://") && !realUrl.startsWith("https://")){
        realUrl = "http://" + realUrl;
    }
    QNetworkRequest req{QUrl(realUrl)};

    // 简单解析headers：每行 key:value
    const auto lines = headerText.split('\n', Qt::SkipEmptyParts);
    for(const auto& line : lines)
    {
        auto idx = line.indexOf(':');
        if(idx <=0) continue;
        QString key = line.left(idx).trimmed();
        QString val = line.mid(idx+1).trimmed();
        req.setRawHeader(key.toUtf8(), val.toUtf8());
    }
    return req;
}

void HttpBackend::sendRequest(const QString &method, const QString &url, const QString &body, const QString &headers)
{
    if(m_isBusy){
        addLog("error: 请求正在进行中，请勿重复发送");
        return;
    }
    cancelRequest();

    QNetworkRequest req = buildRequest(url, headers);
    QByteArray payload = body.toUtf8();

    m_isBusy = true;
    emit isBusyChanged(m_isBusy);
    addLog(QString("==> %1 %2").arg(method, url));

    // 根据HTTP方法执行请求
    QNetworkReply* reply = nullptr;
    QString upperMethod = method.toUpper();
    if(upperMethod == "GET"){
        reply = m_nam->get(req);
    }else if(upperMethod == "POST"){
        reply = m_nam->post(req, payload);
    }else if(upperMethod == "PUT"){
        reply = m_nam->put(req, payload);
    }else if(upperMethod == "DELETE"){
        reply = m_nam->deleteResource(req);
    }else{
        m_lastError = "不支持的请求方法:" + method;
        emit lastErrorChanged(m_lastError);
        m_isBusy = false;
        emit isBusyChanged(m_isBusy);
        addLog(m_lastError);
        return;
    }

    m_activeReply = reply;
    connect(reply, &QNetworkReply::finished, this, &HttpBackend::onReplyFinished);
    connect(reply, &QNetworkReply::errorOccurred, this, &HttpBackend::onReplyError);
}

void HttpBackend::cancelRequest()
{
    if(m_activeReply)
    {
        m_activeReply->abort();
        m_activeReply->deleteLater();
        m_activeReply = nullptr;
    }
    m_isBusy = false;
    emit isBusyChanged(m_isBusy);
}

void HttpBackend::addLog(const QString &msg)
{
    emit logMessage(msg);
}

void HttpBackend::onSaveConfigClicked(const QString &url, const QString &headers)
{
    if(url.isEmpty() || headers.isEmpty()) return ;
    auto *s = SettingsManager::instance();
    s->setLastHttpUrl(url);
    s->setLastHttpHeaders(headers);
    emit onSave(url,headers);
}

void HttpBackend::onLoadConfigClicked()
{
    auto *s = SettingsManager::instance();
    QString url = s->lastHttpUrl();
    QString header = s->lastHttpHeaders();
    if(url.isEmpty() || header.isEmpty()) return;
    m_url = url;
    m_header = header;
    // 信号触发QML界面更新
    emit urlChanged();
    emit headerChanged();
    emit onLoad(url,header);
}

void HttpBackend::onReplyFinished()
{
    auto reply = m_activeReply;
    if(!reply) return;

    m_statusCode = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    m_statusText = reply->attribute(QNetworkRequest::HttpReasonPhraseAttribute).toString();

    // 读取全部响应体
    QByteArray rawBody = reply->readAll();
    QString rawStr = QString::fromUtf8(rawBody);
    m_responseBody = formatJsonIfNeed(rawStr);

    // 读取全部响应头
    QStringList headerList;
    const auto respHeaders = reply->rawHeaderPairs();
    for(const auto& p : respHeaders){
        headerList << QString("%1: %2").arg(p.first, p.second);
    }
    m_responseHeaders = headerList.join("\n");

    // 信号触发QML界面更新
    emit statusCodeChanged(m_statusCode);
    emit statusTextChanged(m_statusText);
    emit responseBodyChanged(m_responseBody);
    emit responseHeadersChanged(m_responseHeaders);

    addLog(QString("<== status: %1 %2").arg(m_statusCode).arg(m_statusText));

    reply->deleteLater();
    m_activeReply = nullptr;
    m_isBusy = false;
    emit isBusyChanged(m_isBusy);
}

void HttpBackend::onReplyError(QNetworkReply::NetworkError err)
{
    Q_UNUSED(err);
    if(!m_activeReply) return;
    m_lastError = m_activeReply->errorString();
    emit lastErrorChanged(m_lastError);
    addLog("network error:" + m_lastError);
}

QString HttpBackend::formatJsonIfNeed(const QString &raw)
{
    // 尝试美化JSON
    if(raw.trimmed().startsWith('{') || raw.trimmed().startsWith('['))
    {
        QJsonDocument doc = QJsonDocument::fromJson(raw.toUtf8());
        if(!doc.isNull()){
            return doc.toJson(QJsonDocument::Indented);
        }
    }
    return raw;
}

// getter实现
int HttpBackend::statusCode() const { return m_statusCode; }
QString HttpBackend::statusText() const { return m_statusText; }
QString HttpBackend::responseBody() const { return m_responseBody; }
QString HttpBackend::responseHeaders() const { return m_responseHeaders; }
bool HttpBackend::isBusy() const { return m_isBusy; }
QString HttpBackend::lastError() const { return m_lastError; }
QString HttpBackend::lastHeader() const{return m_header;}
QString HttpBackend::lastUrl() const{return m_url;}
