#ifndef DHT11_H
#define DHT11_H

#include <QObject>
#include <QString>
#include <QTimer>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>


class Dht11 : public QObject
{
    Q_OBJECT
public:
    explicit Dht11(QObject *parent = nullptr);
    ~Dht11();

    void setCapture(bool flag);
    static QString tempData();
    static QString rhData();

signals:
    void readyReadDht11Data(void);

private slots:
    void timerHandler();    /* 定时器周期性获取温湿度数据，同时发送信号给主窗口，由主窗口刷新显示 */

private:
    QString dht11DevFile = "/dev/dht11";
    QTimer* timer;
    static QString temp;
    static QString rh;
    int readData(void);
};

#endif // DHT11_H
