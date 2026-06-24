/**
   *********************************************************************************************************
   * @file    miscbeepAPP.c 
   * @author  
   * @date    2024/02/15
   * @brief   测试APP，用于测试编写好的驱动文件
   
   *********************************************************************************************************
**/
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>


/**
 *  测试命令:  
 *      1.设置BEEP
 *              ./miscbeepAPP <设备节点文件> <0/1>
 *                  关       ./miscbeepAPP /dev/msicbeep 0               
 *                  开       ./miscbeepAPP /dev/msicbeep 1     
 *      2.获取BEEP状态
 *             ./miscbeepAPP <设备节点文件>      
 */
int main(int argc, char const *argv[])
{
    int fd = -1;
    ssize_t ret = -1;
    int8_t state = -1;
    u_int8_t cmd = -1;
    char const *fileName = argv[1];

    if(argc != 3 && argc != 2){
        printf("Error Usage\r\n");
        return -1;
    }    

    /* 一、打开设备文件 */
    fd = open(fileName, O_RDWR);
    if(fd < 0){
        fprintf(stderr, "open [%s] failed, reson:[%s]\n", fileName, strerror(errno));
        return fd;
    }

    if(2 == argc){              /* 获取BEEP的状态 */
        ret = read(fd, &state, sizeof(state));
        if(ret < 0){
            fprintf(stderr, "read [%s] failed, reson:[%s]\n", fileName, strerror(errno));
            close(fd);
            return ret;
        }
        printf("state = %d\t%s\n", state, state ? "关" : "开");
    }else if(3 == argc){        /* 设置BEEP的状态 */
        cmd = atoi(argv[2]);
        ret = write(fd, &cmd, sizeof(cmd));
        if(ret < 0){
            fprintf(stderr, "write [%s] failed, reson:[%s]\n", fileName, strerror(errno));
            close(fd);
            return ret;
        }
    }

    /* 三、关闭文件 */
    close(fd);

    return 0;
}


