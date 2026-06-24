#include "sr501.h"

#include <QByteArray>

int Sr501::fd = -1;
u_int8_t Sr501::value = 0;
Sr501* Sr501::instance = nullptr;

Sr501::Sr501(QObject *parent) : QObject(parent)
{
    int flags = 0;
    QByteArray devPath = this->sr501DevFile.toLocal8Bit();
    const char* fileName = devPath.constData();

    /* 一、打开设备文件 */
    fd = open(fileName, O_RDONLY);
    if(fd < 0){
        fprintf(stderr, "open [%s] failed, reson:[%s]\n", fileName, strerror(errno));
    }

    /* 二、使用异步通知 */
    //1.注册信号处理函数
    signal(SIGIO, sigHandler);

    //2.设置当前进程接收SIGIO信号
    fcntl(fd, F_SETOWN, getpid());

    //3.开启异步通知
    flags = fcntl(fd, F_GETFL);
    fcntl(fd, F_SETFL, flags | FASYNC);

    /* 三、通过instance来发送信号给主窗口 */
    instance = this;
}

Sr501::~Sr501()
{
    if(fd >= 0)
        close(fd);
    instance = nullptr;
}

void Sr501::emitSignal()
{
    emit readyReadSr501Data(value);
}

void Sr501::sigHandler(int sigNum)
{
    int ret = -1;
    ret = read(fd, &value, sizeof(value));
    if(ret < 0){

    }else{
        //printf("value = %d, %s\n", value, value ? "有人" : "无人");
        instance->emitSignal();
    }
}
