#ifndef HUAWEIIOT_H
#define HUAWEIIOT_H

#include <QObject>
#include <QString>
#include <QJsonDocument>
#include <QNetworkAccessManager>

class HuaweiIOT : public QObject
{
    Q_OBJECT
public:
    explicit HuaweiIOT(QObject *parent = nullptr);
    HuaweiIOT(QObject *parent, QString huawei_account, QString iam_account, QString iam_password,
              QString product_id, QString device_id, QString service_id, QString endpoint);

    QString GetOnlineStatus();
    bool RefreshShadow();
    QString GetAttitudeFromShadow(QString att);
    void SendCmd(QString param, QString value, QString commands);
    void SendCmdList(QStringList param_list, QStringList value_list, QString commands);

private:
    QString HUAWEI_ACCOUNT; //华为账号名【右上角用户-用户名】
    QString IAM_ACCOUNT;    //IAM账户名【右上角用户-统一身份认证-创建用户（编程访问+控制台访问，加入admin用户组）】
    QString IAM_PASSWORD;   //IAM账户密码
    QString PRODUCT_ID;     //产品ID【华为云设备接入-控制台-产品-产品ID】
    QString DEVICE_ID;      //设备ID【华为云设备接入-控制台-设备-所有设备-设备ID】
    QString SERVICE_ID;     //服务ID【华为云设备接入-控制台-产品-点对应的产品-左侧服务列表内服务名】
    QString ENDPOINT;       //HTTPS接入地址【华为云设备接入-控制台-右上角接入信息-HTTPS】
    QString token;
    const int timeout = 1000 * 10;

    QJsonDocument shadow_doc;
    QNetworkAccessManager *cmd_manager;

    QString GetToken();
    QString SendPOST(QString mode);

signals:
    void CmdFinished(bool success, QString result);
};

#endif // HUAWEIIOT_H
