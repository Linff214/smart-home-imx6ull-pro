#include "dht11.h"

#include <QByteArray>

QString Dht11::temp = "";
QString Dht11::rh = "";

Dht11::Dht11(QObject *parent) : QObject(parent)
{
    this->timer = new QTimer(this);
    this->timer->setInterval(1000);
    connect(this->timer, &QTimer::timeout, this, &Dht11::timerHandler);
}

Dht11::~Dht11()
{
    delete this->timer;
}

void Dht11::setCapture(bool flag)
{
    if(flag)
        this->timer->start();
    else
        this->timer->stop();
}

QString Dht11::rhData()
{
    return rh;
}

QString Dht11::tempData()
{
    return temp;
}

void Dht11::timerHandler()
{
    this->readData();
    emit readyReadDht11Data();
}

int Dht11::readData()
{
    int fd = -1;
    int ret = -1;
    unsigned char buf[5] = {0};
    QByteArray devPath = this->dht11DevFile.toLocal8Bit();
    const char* fileName = devPath.constData();

    fd = open(fileName, O_RDONLY);
    if(fd < 0){
        fprintf(stderr, "open [%s] failed, reason:[%s]\n", fileName, strerror(errno));
        return fd;
    }

    ret = read(fd, buf, sizeof(buf));
    if(ret < 0){
        fprintf(stderr, "read [%s] failed, reason:[%s]\n", fileName, strerror(errno));
        close(fd);
        return ret;
    }

    if(buf[0] + buf[1] + buf[2] + buf[3] == buf[4]){
        this->rh = QString("%1.%2 %3").arg(buf[0]).arg(buf[1]).arg("%");
        if(buf[3] & 0x80)
            this->temp = QString("-%1.%2 %3").arg(buf[2]).arg(buf[3] & 0x7f).arg("C");
        else
            this->temp = QString("%1.%2 %3").arg(buf[2]).arg(buf[3]).arg("C");
    }

    close(fd);
    return 0;
}
