#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QLabel>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void on_login_button_clicked();

private:
    void setLogoImage(const QString &imagePath);
    void processLogin();
    void createLogoProgrammatically();  // ДОБАВЬ ЭТУ СТРОКУ

    Ui::MainWindow *ui;
    QLabel *logoLabel;
    bool m_loginInProgress;
};

#endif // MAINWINDOW_H
