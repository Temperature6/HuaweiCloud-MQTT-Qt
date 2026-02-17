#include "huaweiiot.h"
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QEventLoop>
#include <QTimer>

HuaweiIOT::HuaweiIOT(QObject *parent) :
    QObject(parent), cmd_manager(new QNetworkAccessManager(this))
{
    token = GetToken();
}

/**
 * @brief HuaweiIOT::HuaweiIOT
 * @param parent 父对象
 * @param huawei_account 华为账户名【右上角用户-用户名】
 * @param iam_account IAM账户名【右上角用户-统一身份认证-创建用户（编程访问+控制台访问，加入admin用户组）】
 * @param iam_password IAM账户密码
 * @param product_id 产品ID【华为云设备接入-控制台-产品-产品ID】
 * @param device_id 设备ID【华为云设备接入-控制台-设备-所有设备-设备ID】
 * @param service_id 服务ID【华为云设备接入-控制台-产品-点对应的产品-左侧服务列表内服务名】
 * @param endpoint HTTPS接入地址【华为云设备接入-控制台-右上角接入信息-HTTPS】
 */
HuaweiIOT::HuaweiIOT(QObject *parent, QString huawei_account, QString iam_account, QString iam_password,
          QString product_id, QString device_id, QString service_id, QString endpoint) :
    QObject(parent), HUAWEI_ACCOUNT(huawei_account),
    IAM_ACCOUNT(iam_account), IAM_PASSWORD(iam_password), PRODUCT_ID(product_id),
    DEVICE_ID(device_id), SERVICE_ID(service_id), ENDPOINT(endpoint), cmd_manager(new QNetworkAccessManager(this))
{
    token = GetToken();
}

/**
 * @brief HuaweiIOT::GetOnlineStatus 获取设备在线状态
 * @return 在线返回"ONLINE", 不在线返回"OFFLINE"
 */
QString HuaweiIOT::GetOnlineStatus()
{
    QJsonDocument status_doc = QJsonDocument::fromJson(SendPOST("status").toUtf8());
    return status_doc["status"].toString();
}

/**
 * @brief HuaweiIOT::RefreshShadow 刷新设备影子数据
 * @note 如果需要获取最新数据, 调用HuaweiIOT::GetAttitudeFromShadow解析数据之前必须调用此方法刷新数据
 * @return 数据刷新成功返回true
 */
bool HuaweiIOT::RefreshShadow()
{
    //解析JSON
    shadow_doc = QJsonDocument::fromJson(SendPOST("shadow").toUtf8());
    if (shadow_doc.isNull() || !shadow_doc.isObject())
    {
        return false;
    }

    return true;
}

/**
 * @brief HuaweiIOT::GetAttitudeFromShadow 从设备影子数据中解析属性信息
 * @param att 属性名
 * @return 返回属性名对应的值, 任何类型的值都以字符串类型返回
 */
QString HuaweiIOT::GetAttitudeFromShadow(QString att)
{
    QJsonArray shadow_array;
    QJsonObject shadow_obj, reported_obj, properties_obj;
    shadow_array = shadow_doc["shadow"].toArray();
    if (shadow_array.isEmpty())
        return "";

    shadow_obj = shadow_array[0].toObject();
    if (shadow_obj.isEmpty())
        return "";

    reported_obj = shadow_obj["reported"].toObject();
    if (reported_obj.isEmpty())
        return "";

    properties_obj = reported_obj["properties"].toObject();
    if (properties_obj.isEmpty())
        return "";

    return properties_obj[att].toVariant().toString();
}

/**
 * @brief HuaweiIOT::SendCmd 向设备发送命令
 * @param param 参数名
 * @param value 参数对应的值
 * @param commands 命令名
 */
void HuaweiIOT::SendCmd(QString param, QString value, QString commands)
{
    SendCmdList(QStringList(param), QStringList(value), commands);
}

/**
 * @brief HuaweiIOT::SendCmdList 发送带有多个键值对的命令列表
 * @param param_list 参数列表
 * @param value_list 值列表
 * @param commands 命令名
 * @note 参数列表和值列表中的项必须是一一对应的关系
 */
void HuaweiIOT::SendCmdList(QStringList param_list, QStringList value_list, QString commands)
{
    // 构造URL
    QString strurl = "https://%1/v5/iot/%2/devices/%3/commands";
    QUrl url;
    QNetworkRequest request;
    QJsonDocument doc;
    QJsonObject root;
    QJsonObject paras;
    QByteArray body;
    QNetworkReply *reply;
    QTimer timer;
    QEventLoop loop;

    //构造请求URL
    strurl = strurl.arg(ENDPOINT, PRODUCT_ID, DEVICE_ID);
    url = QUrl(strurl);
    request = QNetworkRequest(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("X-Auth-Token", token.toUtf8());

    //生成数据json
    if (param_list.size() != value_list.size())
        return;

    for (int i = 0; i < param_list.size(); i++)
    {
        paras[param_list[i]] = value_list[i];
    }

    root["paras"] = paras;
    root["service_id"] = SERVICE_ID;
    root["command_name"] = commands;

    //生成json格式的请求body
    doc = QJsonDocument(root);
    body = doc.toJson(QJsonDocument::Compact);

    reply = cmd_manager->post(request, body);

    QTimer::singleShot(5000, reply, [reply]() {
        if (reply->isRunning()) reply->abort();
    });

    connect(reply, &QNetworkReply::finished, this, [=]() mutable {
        QString result = reply->readAll();
        bool success = (reply->error() == QNetworkReply::NoError);
        emit CmdFinished(success, result);
        reply->deleteLater();
    });
}

/**
 * @brief HuaweiIOT::GetToken 获取token
 * @return 获取的token
 */
QString HuaweiIOT::GetToken()
{
    QUrl url("https://iam.cn-north-4.myhuaweicloud.com/v3/auth/tokens?nocatalog=false");
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json;charset=utf-8");

    QString jsonString = QString(R"({
        "auth": {
            "identity": {
                "methods": ["password"],
                "password": {
                    "user": {
                        "name": "%1",
                        "password": "%2",
                        "domain": {
                            "name": "%3"
                        }
                    }
                }
            },
            "scope": {
                "project": {
                    "name": "cn-north-4"
                }
            }
        }
    })").arg(IAM_ACCOUNT, IAM_PASSWORD, HUAWEI_ACCOUNT);

    QNetworkAccessManager manager;
    QNetworkReply *reply = manager.post(request, jsonString.toUtf8());

    QEventLoop loop;
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();

    QString token = reply->rawHeader("X-Subject-Token");
    // qDebug() << "Token:" << token;

    reply->deleteLater();
    return token;
}

/**
 * @brief HuaweiIOT::SendPOST 发送获取设备数据的请求
 * @param mode 需要获取的数据，status为设备状态，shadow为设备影子
 * @return 返回POST请求返回的字符串
 */
QString HuaweiIOT::SendPOST(QString mode)
{
    // 构造URL
    QString strurl;
    QUrl url;
    QNetworkRequest request;
    QNetworkAccessManager manager;
    QNetworkReply *reply;
    QEventLoop loop;
    QString result;

    if (mode == "shadow")
    {
        strurl = "https://%1/v5/iot/%2/devices/%3/shadow";
    }
    else if (mode == "status")
    {
        strurl = "https://%1/v5/iot/%2/devices/%3";
    }
    strurl = strurl.arg(ENDPOINT, PRODUCT_ID, DEVICE_ID);

    url = QUrl(strurl);
    request = QNetworkRequest(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("X-Auth-Token", token.toUtf8());

    //发送GET请求
    reply = manager.get(request);

    //同步等待
    QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
    loop.exec();

    result = reply->readAll();
    reply->deleteLater();

    return result;
}
