#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#if _MSC_VER >= 1600
#pragma execution_character_set(push, "utf-8")
#endif
#include "qcustomplot/qcustomplot.h"
#include <QMainWindow>
#include <qserialport.h>     // 串口通信类
#include <qserialportinfo.h> // 串口信息类
QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();
    void readProductSerialPortData(void);

    void openProductSerialPort(void);
    void closeProductSerialPort(void);
    void graph_reset(uint8_t argument);
    std::vector<QCustomPlot *> graph_value_vector;
    QSerialPort *productSerialPort; // 牙刷硬件层
    // Qproduct* product;               // 牙刷协议层
    QTimer *productSerialPortTimer = new QTimer(this);
    QByteArray productSerialPortBuf = 0;
    QLabel *uartStatusLabel = nullptr;
    QTimer *scanSerialPortsTimer = new QTimer(this);
    QCustomPlot *plot;
    QTimer *uiTimer;
    QElapsedTimer elapsedTimer;

    QVector<double> bufferX;
    QVector<double> bufferY;

    double sampleRate = 200000.0; // 200kHz
    double currentTime = 0;

private slots:
    void on_productConnectButton_clicked();
    void on_productDisconnectButton_clicked();
    void scanSerialPorts();
    void on_pushButton_clicked();
    void updatePlot();
    void handleProductSerialPortError(QSerialPort::SerialPortError error);
    void refreshProductUartState(int state);
    void processReceivedData(const QByteArray &data);

signals:
    void refreshProductSerialPortState(int);

private:
    Ui::MainWindow *ui;
};
#endif // MAINWINDOW_H
