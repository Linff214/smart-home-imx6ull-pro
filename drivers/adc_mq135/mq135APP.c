/**
   *********************************************************************************************************
   * @file    mq135APP.c 
   * @author  
   * @date    2025/03/21
   * @brief   测试APP，用于测试编写好的驱动文件
   * 
   *             mq135的驱动程序其实就是SOC的ADC外设的驱动程序，NXP已经写好了
   *             我们直接使用ADC外设去处理mq135输出的模拟信号，从而就可以计算出空气质量
   * 
   *********************************************************************************************************
**/
#include "stdio.h"
#include "unistd.h"
#include "sys/types.h"
#include "sys/stat.h"
#include "sys/ioctl.h"
#include "fcntl.h"
#include "stdlib.h"
#include "string.h"
#include <poll.h>
#include <sys/select.h>
#include <sys/time.h>
#include <signal.h>
#include <fcntl.h>
#include <errno.h>

#define     MQ135_READ_TIMES    10

/* 字符串转数字，将浮点小数字符串转换为浮点数数值 */
#define SENSOR_FLOAT_DATA_GET(ret, index, str, member)\
	ret = file_data_read(file_path[index], str);\
	dev->member = atof(str);\
	
/* 字符串转数字，将整数字符串转换为整数数值 */
#define SENSOR_INT_DATA_GET(ret, index, str, member)\
	ret = file_data_read(file_path[index], str);\
	dev->member = atoi(str);\

/* icm20608 iio框架对应的文件路径 */
static char *file_path[] = {
	"/sys/bus/iio/devices/iio:device0/in_voltage_scale",
	"/sys/bus/iio/devices/iio:device0/in_voltage1_raw",
};

/* 文件路径索引，要和file_path里面的文件顺序对应 */
enum path_index {
	IN_VOLTAGE_SCALE = 0,
	IN_VOLTAGE_RAW,
};

/*
 * ap3216c数据设备结构体
 */
struct adc_dev{
	int raw;
	float scale;
	float act;
};

struct adc_dev mq135;

/**
    * @brief			    : 读取指定文件内容
    * @param    filename 	: 要读取的文件路径
    * @param    str 		: 读取到的文件字符串
    * @return 				: 0 成功;其他 失败
*/
static int file_data_read(char *filename, char *str)
{
	int ret = 0;
	FILE *fp;

    fp = fopen(filename, "r"); /* 只读打开 */
    if(fp == NULL) {
		printf("can't open file %s\r\n", filename);
		return -1;
	}

	ret = fscanf(fp, "%s", str);
    if(!ret) {
        printf("file read error!\r\n");
    } else if(ret == EOF) {
        /* 读到文件末尾的话将文件指针重新调整到文件头 */
        fseek(fp, 0, SEEK_SET);  
    }

	fclose(fp);	/* 关闭文件 */	

	return 0;
}


/**
    * @brief			    : 获取adc数据
    * @param dev 	        : 设备结构体
    * @return 				: 0 成功;其他 失败
*/
static int adc_read(struct adc_dev *dev)
{
	int ret = 0;
	char str[50];

	SENSOR_FLOAT_DATA_GET(ret, IN_VOLTAGE_SCALE, str, scale);
	SENSOR_INT_DATA_GET(ret, IN_VOLTAGE_RAW, str, raw);

	/* 转换得到实际电压值V */
	dev->act = (dev->scale * dev->raw)/1000.f;

	return ret;
}


int main(int argc, char *argv[])
{
	int ret = 0;

	if (argc != 1) {
		printf("Error Usage!\r\n");
		return -1;
	}

	while (1) {
		ret = adc_read(&mq135);
		if(ret == 0) { 			/* 数据读取成功 */
			printf("ADC原始值：%d，电压值：%.3fV\r\n", mq135.raw, mq135.act);
		}
		usleep(200000); /* 100ms */
	}

	return 0;
}
