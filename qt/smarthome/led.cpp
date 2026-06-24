#include "led.h"

#include <QByteArray>

Led::Led(QObject *parent) : QObject(parent)
{

}

/* 获取LED的状态 */
bool Led::getLedState()
{
    char state = -1;
    int fd = -1;
    int ret = -1;
    QByteArray devPath = this->ledDevFile.toLocal8Bit();
    const char* fileName = devPath.constData();

    fd = open(fileName, O_RDONLY);
    if(fd < 0){
        fprintf(stderr, "open [%s] failed, reason:[%s]\n", fileName, strerror(errno));
        return false;
    }

    ret = read(fd, &state, sizeof(state));
    if(ret < 0){
        fprintf(stderr, "read [%s] failed, reason:[%s]\n", fileName, strerror(errno));
        close(fd);
        return false;
    }

    close(fd);

    return state ? false : true;
}

/**
 *  设置LED的状态
 *     控制之前应该先检查LED的状态，防止被其他线程(蓝牙)修改
 */
int Led::setLedState(int value)
{
    int fd = -1;
    int ret = -1;
    char cmd = -1;
    bool state = this->getLedState();
    QByteArray devPath = this->ledDevFile.toLocal8Bit();
    const char* fileName = devPath.constData();

    fd = open(fileName, O_WRONLY);
    if(fd < 0){
        fprintf(stderr, "open [%s] failed, reason:[%s]\n", fileName, strerror(errno));
        return fd;
    }

    if(value < 0)
        cmd = !state;
    else
        cmd = value;
    ret = write(fd, &cmd, sizeof(cmd));
    if(ret < 0){
        fprintf(stderr, "write [%s] failed, reason:[%s]\n", fileName, strerror(errno));
        close(fd);
        return ret;
    }

    close(fd);

    return 0;
}
