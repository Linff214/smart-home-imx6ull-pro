#include "stepper.h"

#include <QByteArray>

Stepper::Stepper(QObject *parent) : QObject(parent)
{
}

int Stepper::getAngle()
{
    int fd = -1;
    int ret = -1;
    int angle = 0;
    QByteArray devPath = this->stepperDevFile.toLocal8Bit();
    const char* fileName = devPath.constData();

    fd = open(fileName, O_RDONLY);
    if(fd < 0){
        fprintf(stderr, "open [%s] failed, reason:[%s]\n", fileName, strerror(errno));
        return -1;
    }

    ret = read(fd, &angle, sizeof(angle));
    if(ret < 0){
        fprintf(stderr, "read [%s] failed, reason:[%s]\n", fileName, strerror(errno));
        close(fd);
        return -2;
    }

    close(fd);
    return angle;
}

int Stepper::setAngle(int angle)
{
    if(angle < 0 || angle > 180)
        return -1;

    int fd = -1;
    int ret = -1;
    QByteArray devPath = this->stepperDevFile.toLocal8Bit();
    const char* fileName = devPath.constData();

    fd = open(fileName, O_WRONLY);
    if(fd < 0){
        fprintf(stderr, "open [%s] failed, reason:[%s]\n", fileName, strerror(errno));
        return fd;
    }

    ret = write(fd, &angle, sizeof(angle));
    if(ret < 0){
        fprintf(stderr, "write [%s] failed, reason:[%s]\n", fileName, strerror(errno));
        close(fd);
        return ret;
    }

    close(fd);
    return 0;
}
