#include "mq135.h"

Mq135::Mq135(QObject *parent) : QObject(parent)
{
    this->timer = new QTimer(this);
    this->timer->setInterval(1500);
    connect(this->timer, &QTimer::timeout, this, &Mq135::timerHandler);
}

Mq135::~Mq135()
{
    delete this->timer;
}

void Mq135::setCapture(bool flag)
{
    if(flag)
        this->timer->start();
    else
        this->timer->stop();
}

QString Mq135::airData()
{
    return this->air;
}

void Mq135::timerHandler()
{
    this->air = this->readData();
    emit readyReadmq135Data();
}

QString Mq135::readData()
{
    char buf[10];
    int ret = -1;
    FILE *fp = NULL;
    const char* fileName = "/sys/bus/iio/devices/iio:device0/in_voltage1_raw";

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
