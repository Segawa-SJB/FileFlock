#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QString>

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
    void browseSource();
    void browseDestination();
    void startTransfer();

    void pauseTransfer();
    void cancelTransfer();
    void openDestination();
    void openQueue();

private:
    Ui::MainWindow *ui;

    QString sourcePath;
    QString destinationPath;
};

#endif // MAINWINDOW_H