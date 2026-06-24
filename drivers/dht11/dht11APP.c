/**
   *********************************************************************************************************
   * @file    dht11APP.c 
   * @author  
   * @date    2025/04/12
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
 *              ./dht11APP /dev/dht11   
 */
int main(int argc, char const *argv[])
{
    int fd = -1;
    ssize_t ret = -1;
    u_int8_t buf[5] = {0};
    char const *fileName = argv[1];

    if(argc != 2){
        printf("Error Usage\r\n");
        return -1;
    }    

    /* 一、打开设备文件 */
    fd = open(fileName, O_RDWR);
    if(fd < 0){
        fprintf(stderr, "open [%s] failed, reson:[%s]\n", fileName, strerror(errno));
        return fd;
    }

    while(1)
    {
        ret = read(fd, buf, sizeof(buf));
        if(ret < 0){
            fprintf(stderr, "read [%s] failed, reson:[%s]\n", fileName, strerror(errno));
            close(fd);
            return ret;
        }else{
            /* 对数据进行校验 */
            if(buf[0] + buf[1] + buf[2] + buf[3] != buf[4]){
                printf("data invalid\n");
            }else{
                if(buf[3] & 0x80)
                    printf("humidity = %d.%d\%RH, temperature = -%d.%d℃\n", buf[0], buf[1], buf[2], buf[3]);
                else
                    printf("humidity = %d.%d\%RH, temperature = %d.%d℃\n", buf[0], buf[1], buf[2], buf[3]);
            }
        }

        usleep(1000000); /* 200ms */
    }

    /* 三、关闭文件 */
    close(fd);

    return 0;
}


