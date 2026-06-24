#include "ap3216c.h"

Ap3216c::Ap3216c(QObject *parent) : QObject(parent)
{
    this->timer = new QTimer(this);
    this->timer->setInterval(500);      /* 每隔500ms采集并刷新一次传感器数据 */
    connect(this->timer, &QTimer::timeout, this, &Ap3216c::timerHandler);
}

Ap3216c::~Ap3216c()
{
    delete this->timer;
}

/**
    * @brief          : 开启捕获/关闭捕获传感器数据(通过打开或关闭定时器)
    * @param  flag    : true，开启捕获；false，关闭捕获
    * @retval         : 成功，0；失败，负数
*/
void Ap3216c::setCapture(bool flag)
{
    if(flag)
        this->timer->start();
    else
        this->timer->stop();
}

/* 返回ap3216c的私有属性给其他对象使用 */
QString Ap3216c::irData()
{
    return this->ir;
}

QString Ap3216c::psData()
{
    return this->ps;
}

QString Ap3216c::alsData()
{
    return this->als;
}

QString Ap3216c::readIrData()
{
    char buf[10];
    int ret = 0;
    FILE *fp = NULL;
    const char* fileName = "/sys/bus/iio/devices/iio:device1/in_intensity_ir_raw";

    fp = fopen(fileName, "r");
    if(fp == NULL) {
        fprintf(stderr, "open [%s] failed, reason:[%s]\n", fileName, strerror(errno));
        return "open file error!";
    }

    ret = fscanf(fp, "%s", buf);
    if(!ret) {
        fprintf(stderr, "read [%s] failed, reason:[%s]\n", fileName, strerror(errno));
    } else if(ret == EOF) {     /* 读到文件末尾的话将文件指针重新调整到文件头 */
        fseek(fp, 0, SEEK_SET);
    }

    fclose(fp);

    return QString(buf);
}

QString Ap3216c::readPsData()
{
    char buf[10];
    int ret = 0;
    FILE *fp = NULL;
    const char* fileName = "/sys/bus/iio/devices/iio:device1/in_proximity_raw";

    fp = fopen(fileName, "r");
    if(fp == NULL) {
        fprintf(stderr, "open [%s] failed, reason:[%s]\n", fileName, strerror(errno));
        return "open file error!";
    }

    ret = fscanf(fp, "%s", buf);
    if(!ret) {
        fprintf(stderr, "read [%s] failed, reason:[%s]\n", fileName, strerror(errno));
    } else if(ret == EOF) {
        fseek(fp, 0, SEEK_SET);
    }

    fclose(fp);

    return QString(buf);
}

QString Ap3216c::readAlsData()
{
    char buf[10];
    int ret = 0;
    FILE *fp = NULL;
    const char* fileName = "/sys/bus/iio/devices/iio:device1/in_intensity_clear_raw";

    fp = fopen(fileName, "r");
    if(fp == NULL) {
        fprintf(stderr, "open [%s] failed, reason:[%s]\n", fileName, strerror(errno));
        return "open file error!";
    }

    ret = fscanf(fp, "%s", buf);
    if(!ret) {
        fprintf(stderr, "read [%s] failed, reason:[%s]\n", fileName, strerror(errno));
    } else if(ret == EOF) {
        fseek(fp, 0, SEEK_SET);
    }

    fclose(fp);

    return QString(buf);
}

/* 定时器处理函数，用于周期性获取传感器数据 */
void Ap3216c::timerHandler()
{
    this->ir = readIrData();
    this->ps = readPsData();
    this->als = readAlsData();
    /* 获取完数据后，发送信号给主界面，主界面负责刷新显示 */
    emit readyReadAp3216cData();
}
