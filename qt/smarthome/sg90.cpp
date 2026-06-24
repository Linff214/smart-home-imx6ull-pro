#include "sg90.h"

Sg90::Sg90(QObject *parent) : QObject(parent)
{

}

/**
    * @brief          : 获取舵机的角度
    * @param          : 无
    * @retval         : 成功，角度值；失败，负数
*/
int Sg90::getSg90Angle()
{
    int fd = -1;
    int ret = -1;
    int duty_cycle = -1;
    unsigned char angle = 0;
    const char* fileName = this->sg90DevFile.toStdString().data();

    fd = open(fileName, O_RDONLY);
    if(fd < 0){
        fprintf(stderr, "open [%s] failed, reason:[%s]\n", fileName, strerror(errno));
        return -1;
    }

    ret = read(fd, &duty_cycle, sizeof(duty_cycle));
    if(ret < 0){
        fprintf(stderr, "read [%s] failed, reason:[%s]\n", fileName, strerror(errno));
        close(fd);
        return -2;
    }
    angle = 90 * ((duty_cycle - 500000) / 1000000.0);

    close(fd);

    return angle;
}

/**
    * @brief          : 设置舵机的角度
    * @param  angle   : 角度值(0 ~ 180)
    * @retval         : 成功，0；失败，负数
*/
int Sg90::setSg90Angle(int angle)
{
    if(angle < 0 || angle > 180)
        return -1;

    int fd = -1;
    int ret = -1;
    const char* fileName = this->sg90DevFile.toStdString().data();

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
