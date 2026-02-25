#include "mainwindow.h"
#include "qcustomplot/qcustomplot.h"
#include "ui_mainwindow.h"
#if _MSC_VER >= 1600
#pragma execution_character_set(push, "utf-8")
#endif
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
   productSerialPort(new QSerialPort(this)) , ui(new Ui::MainWindow)
{
    ui->setupUi(this);


    // 创建 plot
    plot = new QCustomPlot(ui->frame);
    plot->legend->setVisible(true);

    plot->xAxis->setLabel("Time (s)");
    plot->yAxis->setLabel("Current (uA)");

    plot->xAxis->setRange(0, 2);
    plot->yAxis->setRange(-500, 500);

    plot->setInteractions(QCP::iRangeDrag | QCP::iRangeZoom);
    plot->setNotAntialiasedElements(QCP::aeAll);

    // 加入布局（只加一次，不要循环）
    QVBoxLayout *layout = new QVBoxLayout(ui->frame);
    layout->addWidget(plot);

    // 曲线数量
    const int N = 1;
    static const char *names[N] = { "电流 (uA)" };

    for (int i = 0; i < N; ++i)
    {
        plot->addGraph();

        QColor color = QColor::fromHsv((i * 120) % 360, 255, 220);

        plot->graph(i)->setPen(QPen(color, 2));
        plot->graph(i)->setBrush(Qt::NoBrush);
        plot->graph(i)->setName(names[i]);
    }

    plot->replot();
    plot->setOpenGl(true);
    plot->setNotAntialiasedElements(QCP::aeAll);
    plot->graph(0)->setAdaptiveSampling(true);


    uiTimer = new QTimer(this);
    connect(uiTimer, &QTimer::timeout, this, &MainWindow::updatePlot);


    uartStatusLabel = new QLabel("uart连接：<font color='red'>wait</font>");
    ui->statusbar->addPermanentWidget(uartStatusLabel);
    scanSerialPortsTimer->start(1000);  // 每秒刷新一次
    connect(this->productSerialPort, SIGNAL(error(QSerialPort::SerialPortError)), this,
            SLOT(handleProductSerialPortError(QSerialPort::SerialPortError)));
    connect(scanSerialPortsTimer, SIGNAL(timeout()), this, SLOT(scanSerialPorts()));
    connect(this, SIGNAL(refreshProductSerialPortState(int)), this, SLOT(refreshProductUartState(int)));
    connect(productSerialPort, &QSerialPort::readyRead, this, [=]() {
        productSerialPortTimer->start(10);                          // 设置100毫秒的延时
        productSerialPortBuf.append(productSerialPort->readAll());  // 将读到的数据放入缓冲区
    });
}
void MainWindow::graph_reset(uint8_t argument) {
    qDebug() << "graph_reset:" << argument;

    for (uint8_t chan = 0; chan < graph_value_vector.size(); chan++) {
        graph_value_vector[chan]->graph(0)->clearData();
    }
}
MainWindow::~MainWindow()
{
    delete ui;
}
void MainWindow::on_productConnectButton_clicked() {
    openProductSerialPort();
    ui->productComNameCombo->setEnabled(false);
    ui->productConnectButton->setEnabled(false);
    ui->lineEdit_6->setEnabled(false);
}

void MainWindow::on_productDisconnectButton_clicked() {
    closeProductSerialPort();
    ui->productComNameCombo->setEnabled(true);
    ui->productConnectButton->setEnabled(true);
    ui->lineEdit_6->setEnabled(true);

}
void MainWindow::readProductSerialPortData() {
    productSerialPortTimer->stop();              // 关闭定时器
    QByteArray dataTemp = productSerialPortBuf;  // 读取缓冲区数据


    // if (isBrushLogGet)
    //     log->save_brush_log(0, "new", dataTemp);
    processReceivedData(dataTemp);//数据处理在这，可以封装一个类去处理


    // ui->msgEdit->appendPlainText(QString::fromUtf8(dataTemp));
    productSerialPortBuf.clear();  // 清除缓冲区
}

void MainWindow::processReceivedData(const QByteArray& data) {
    static QString logString = "";

    // 将接收到的数据添加到日志字符串中
    logString += data;


}

void MainWindow::handleProductSerialPortError(QSerialPort::SerialPortError error) {
    qDebug() << "ProductSerialPort串口问题" << error;
    if (error == QSerialPort::PermissionError) {
        closeProductSerialPort();
        // QMessageBox::warning(NULL, "警告", " 产品串口连接断开！\t\r\n");

        // showlog("蓝牙连接断开");
    }
}
void MainWindow::refreshProductUartState(int state) {
    if (state)
        // showlog("product串口连接成功");
        ;
    else {
        ui->productComNameCombo->setEnabled(true);
        ui->productConnectButton->setEnabled(true);
        // showlog("product串口连接断开");
    }
}

void MainWindow::scanSerialPorts() {
    QList<QSerialPortInfo> ports = QSerialPortInfo::availablePorts();

    auto updateComboBox = [](QComboBox* comboBox, const QList<QSerialPortInfo>& ports) {
        if (!comboBox) {
            return;
        }

        // 获取当前的项目列表
        QSet<QString> currentItems;
        for (int i = 0; i < comboBox->count(); ++i) {
            currentItems.insert(comboBox->itemText(i));
        }

        // 添加新的项目
        for (const QSerialPortInfo& info : ports) {
            if (!currentItems.contains(info.portName())) {
                comboBox->addItem(info.portName());
            }
            currentItems.remove(info.portName());  // 移除已存在的项目
        }

        // 移除不存在的项目
        for (const QString& item : currentItems) {
            int index = comboBox->findText(item);
            if (index != -1) {
                comboBox->removeItem(index);
            }
        }
    };

    updateComboBox(ui->productComNameCombo, ports);
}
void MainWindow::openProductSerialPort() {
    if (productSerialPort->isOpen()) {
        disconnect(productSerialPortTimer, &QTimer::timeout, this,
                   &MainWindow::readProductSerialPortData);  // timeout执行真正的读取操作
        productSerialPort->close();
    }

    // 设置串口名
    productSerialPort->setPortName(ui->productComNameCombo->currentText());
    // 设置波特率
    productSerialPort->setBaudRate(ui->lineEdit_6->text().toInt());
    // 设置数据位
    productSerialPort->setDataBits(QSerialPort::Data8);
    // 设置校验位
    productSerialPort->setParity(QSerialPort::NoParity);
    // 设置停止位
    productSerialPort->setStopBits(QSerialPort::OneStop);
    productSerialPort->setReadBufferSize(4096);

    // 设置流控制
    productSerialPort->setFlowControl(QSerialPort::NoFlowControl);  // 设置为无流控制

    if (productSerialPort->open(QIODevice::ReadWrite)) {
        // 启用RTS信号
        productSerialPort->setRequestToSend(true);
        // 启用DTR信号
        productSerialPort->setDataTerminalReady(true);

        // showlog("串口连接成功");
        // emit refreshProductSerialPortState(1);
        uartStatusLabel->setText("uart连接:<font color='green'>成功</font>");
        //  at->ask_mac();//连接串口过程，复位牙刷写入资源复位损坏
        connect(productSerialPortTimer, &QTimer::timeout, this,
                &MainWindow::readProductSerialPortData);  // timeout执行真正的读取操作
    } else {
        // QMessageBox::warning(NULL, "警告", " 串口被占用！\t\r\n");
        // showlog("打开错误");
    }
}

void MainWindow::closeProductSerialPort() {
    // // 启用RTS信号
    // productSerialPort->setRequestToSend(false);
    // // 启用DTR信号
    // productSerialPort->setDataTerminalReady(false);
    if (productSerialPort->isOpen())
        productSerialPort->close();
    disconnect(productSerialPortTimer, &QTimer::timeout, this,
               &MainWindow::readProductSerialPortData);  // timeout执行真正的读取操作


    uartStatusLabel->setText("uart连接:<font color='red'>失败</font>");
    // emit refreshProductSerialPortState(0);
}

void MainWindow::on_pushButton_clicked()
{  bufferX.clear();
    bufferY.clear();
    currentTime = 0;

    elapsedTimer.start();
    uiTimer->start(50); // 50ms刷新一次 (20 FPS)

}

void MainWindow::updatePlot()
{
    static double t = 0;
    const int pointsPerFrame = 1000;
    const double dt = 0.0001;

    QVector<double> x(pointsPerFrame), y(pointsPerFrame);

    for (int i = 0; i < pointsPerFrame; ++i)
    {
        x[i] = t;
        y[i] = i % 100;
        t += dt;
    }

    plot->graph(0)->addData(x, y);

    // 只保留最近1秒
    plot->graph(0)->data()->removeBefore(t - 1.0);

    // 不每帧setRange，改成偶尔更新
    plot->xAxis->setRange(t, 1, Qt::AlignRight);

    plot->replot(QCustomPlot::rpQueuedReplot);
}

