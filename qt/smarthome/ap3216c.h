#ifndef AP3216C_H
#define AP3216C_H

#include <QObject>
#include <QTimer>
#include <QString>
#include <stdio.h>
#include <errno.h>
#include <string.h>

class Ap3216c : public QObject
{
    Q_OBJECT
public:
    explicit Ap3216c(QObject *parent = nullptr);
    ~Ap3216c();

    void setCapture(bool flag);
    QString irData();
    QString psData();
    QString alsData();

signals:
    void readyReadAp3216cData(void);

private slots:
    void timerHandler(void);

private:
    QString ap3216cDevFile = "/sys/bus/iio/devices/iio:device1";    /* ap3216c的设备节点文件 */
    QString ir;     /* 红外强度  */
    QString ps;     /* 接近距离 */
    QString als;    /* 环境光强度 */
    QTimer* timer;  /* 定时器，用于周期性获取传感器数据 */

    QString readIrData(void);
    QString readPsData(void);
    QString readAlsData(void);
};

#endif // AP3216C_H
