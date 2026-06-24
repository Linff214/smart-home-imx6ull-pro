/**
   *********************************************************************************************************
   * @file    sr501APP.c 
   * @author  
   * @date    2025/04/07
   * @brief   异步通知 测试APP
   *          当设备可操作时，设备对应驱动程序就会向应用程序发送一个信号，
   *                    应用程序捕获这个信号，然后就可以对设备进行操作了。
   *          如何在应用程序使用异步通知?
   *            (1)注册信号处理函数   (捕获到信号应该干什么事)
   *            (2)使用fcntl函数设置本进程接收SIGIO函数
   *            (3)使用fcntl函数开启异步通知
   *            
   *********************************************************************************************************
**/
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <stdlib.h>
#include <signal.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>

int fd = -1;

void sigio_handler(int sig_num)
{
    u_int8_t value = 0;
    int ret = -1;
    ret = read(fd, &value, sizeof(value));
    if(ret < 0){

    }else{
        printf("value = %d, %s\n", value, value ? "有人" : "无人");
    }
}

/**
 *  测试命令: ./sr501APP <设备节点文件>    ./sr501APP /dev/sr501            
 */
int main(int argc, char const *argv[])
{
    int ret = -1;
    int flags = 0;
    char const *fileName = argv[1];

    if(argc != 2){
        printf("Error Usage\r\n");
        return -1;
    }    

    /* 一、打开设备文件 */
    fd = open(fileName, O_RDONLY);
    if(fd < 0){
        fprintf(stderr, "open [%s] failed, reson:[%s]\n", fileName, strerror(errno));
        return fd;
    }

    /* 二、使用异步通知 */
    //1.注册信号处理函数
    signal(SIGIO, sigio_handler);

    //2.设置当前进程接收SIGIO信号
    fcntl(fd, F_SETOWN, getpid());

    //3.开启异步通知
    flags = fcntl(fd, F_GETFL);
    fcntl(fd, F_SETFL, flags | FASYNC);

    while(1)
    {
        sleep(2);
    }

    /* 三、关闭文件 */
    close(fd);

    return 0;
}


