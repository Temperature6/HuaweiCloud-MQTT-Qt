#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "huaweicloud_conf.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    data_refresh_timer = new QTimer();
    data_refresh_timer->setInterval(5000);
    data_refresh_timer->start();
    status_refresh_timer = new QTimer();
    status_refresh_timer->setInterval(10000);
    status_refresh_timer->start();

    hwiot = new HuaweiIOT(
        this,
        CONF_HUAWEI_ACCOUNT,  //华为账号名
        CONF_IAM_ACCOUNT,       //IAM账号名
        CONF_IAM_PASSWORD,   //IAM密码
        CONF_PRODUCT_ID, //产品ID
        CONF_DEVICE_ID,   //设备ID
        CONF_SERVICE_ID, //服务名
        CONF_ENDPOINT //接入点
        );

    refresh_data();
    refresh_status();

    connect(ui->btn_update_th, &QPushButton::clicked, this, &MainWindow::update_threshold);
    connect(ui->btn_send_cmd, &QPushButton::clicked, this, &MainWindow::send_command);
    connect(data_refresh_timer, &QTimer::timeout, this, &MainWindow::refresh_data);
    connect(status_refresh_timer, &QTimer::timeout, this, &MainWindow::refresh_status);
    connect(hwiot, &HuaweiIOT::CmdFinished, this, &MainWindow::send_finished);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::refresh_data()
{
    hwiot->RefreshShadow();

    ui->lcd_DO->display(hwiot->GetAttitudeFromShadow("DO").toInt());
    ui->lcd_PH->display(hwiot->GetAttitudeFromShadow("PH").toInt());
    ui->lcd_temp->display(hwiot->GetAttitudeFromShadow("Temp").toInt());
}

void MainWindow::refresh_status()
{
    ui->lb_online_state->setText(hwiot->GetOnlineStatus());
}

void MainWindow::send_command()
{
    ui->btn_send_cmd->setEnabled(false);
    ui->btn_update_th->setEnabled(false);
    hwiot->SendCmd(
        ui->cb_param->currentText(),
        QString::number(ui->sb_value->value()),
        ui->cb_cmd->currentText()
        );
}

void MainWindow::send_finished(bool success, QString result)
{
    (void)success;
    ui->btn_send_cmd->setEnabled(true);
    ui->btn_update_th->setEnabled(true);
    qDebug() << result;
}

void MainWindow::update_threshold()
{
    ui->btn_send_cmd->setEnabled(false);
    ui->btn_update_th->setEnabled(false);

    QStringList param_list = {
        "min_temp",
        "max_temp",
        "min_ph",
        "max_ph",
    };
    QStringList value_list = {
        QString::number(ui->sb_temp_th_min->value()),
        QString::number(ui->sb_temp_th_max->value()),
        QString::number(ui->sb_ph_th_min->value()),
        QString::number(ui->sb_ph_th_max->value()),
    };

    hwiot->SendCmdList(param_list, value_list, "UpdateThreshold");
}
