#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include "huaweiiot.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    QTimer *data_refresh_timer;
    QTimer *status_refresh_timer;

    HuaweiIOT *hwiot;

    void refresh_data();
    void refresh_status();
    void send_command();
    void send_finished(bool success, QString result);
    void update_threshold();

private:
    Ui::MainWindow *ui;
};
#endif // MAINWINDOW_H
