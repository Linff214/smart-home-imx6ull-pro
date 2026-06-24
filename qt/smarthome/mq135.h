#ifndef MQ135_H
#define MQ135_H

#include <QObject>
#include <QTimer>
#include <QString>
#include <stdio.h>
#include <errno.h>
#include <string.h>

class Mq135 : public QObject
{
    Q_OBJECT
public:
    explicit Mq135(QObject *parent = nullptr);
    ~Mq135();

    void setCapture(bool flag);
    QString airData();

signals:
    void readyReadmq135Data(void);

private slots:
    void timerHandler(void);

private:
    QString mq135cDevFile = "/sys/bus/iio/devices/iio:device0";    /* mq135的设备节点文件 */
    QString air;
    QTimer* timer;
    QString readData(void);
};

#endif // MQ135_H
