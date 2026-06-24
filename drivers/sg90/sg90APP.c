/**
   *********************************************************************************************************
   * @file    sg90APP.c 
   * @author  
   * @date    2025/03/28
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
 *      1.设置舵机角度
 *              ./sg90APP <设备节点文件> <角度值 0-180>
 *                        ./sg90APP /dev/sg90 90               
 *      2.获取舵机角度
 *             ./sg90APP <设备节点文件>      
 */
int main(int argc, char const *argv[])
{
    int fd = -1;
    ssize_t ret = -1;
    int duty_cycle = 0;
    u_int8_t angle = -1;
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

    if(2 == argc){              /* 获取舵机的角度 */
        ret = read(fd, &duty_cycle, sizeof(duty_cycle));
        if(ret < 0){
            fprintf(stderr, "read [%s] failed, reson:[%s]\n", fileName, strerror(errno));
            close(fd);
            return ret;
        }
        angle = 90 * ((duty_cycle - 500000) / 1000000.0);
        printf("angle = %d\n", angle);
    }else if(3 == argc){        /* 设置舵机的角度 */
        angle = atoi(argv[2]);
        ret = write(fd, &angle, sizeof(angle));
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


