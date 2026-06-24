/**
   *********************************************************************************************************
   * @file    ap3216cAPP.c 
   * @author  
   * @date    2025/03/21
   * @brief   测试APP，用于测试编写好的驱动文件
   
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
	"/sys/bus/iio/devices/iio:device0/in_intensity_clear_raw",
	"/sys/bus/iio/devices/iio:device0/in_intensity_clear_scale",
	"/sys/bus/iio/devices/iio:device0/in_intensity_ir_raw",
	"/sys/bus/iio/devices/iio:device0/in_proximity_raw",
};

/* 文件路径索引，要和file_path里面的文件顺序对应 */
enum path_index {
	IN_ALS_RAW = 0,
	IN_ALS_SCALE,
	IN_IR_RAW,
	IN_PS_RAW,
};

/*
 * ap3216c数据设备结构体
 */
struct ap3216c_dev{
    int als_raw, ir_raw, ps_raw;
    float als_scale;
    float als_act;
};

struct ap3216c_dev ap3216c;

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
    * @brief			    : 获取ap3216c数据
    * @param dev 	        : ap3216c数据结构体，用于保存获取到的数据
    * @return 				: 0 成功;其他 失败
*/
static int sensor_read(struct ap3216c_dev *dev)
{
	int ret = 0;
	char str[50];

	/* 1、获取als + ir + ps原始数据 */
	SENSOR_INT_DATA_GET(ret, IN_ALS_RAW, str, als_raw);
	SENSOR_INT_DATA_GET(ret, IN_IR_RAW, str, ir_raw);
	SENSOR_INT_DATA_GET(ret, IN_PS_RAW, str, ps_raw);

	/* 2、获取als分辨率 */
	SENSOR_FLOAT_DATA_GET(ret, IN_ALS_SCALE, str, als_scale);

	/* 3、转换为实际数值 */
	dev->als_act = dev->als_raw * dev->als_scale;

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
		ret = sensor_read(&ap3216c);
		if(ret == 0) { 			/* 数据读取成功 */
			printf("\r\n原始值:\r\n");
			printf("als = %d, ir = %d, ps = %d\r\n", ap3216c.als_raw, ap3216c.ir_raw, ap3216c.ps_raw);
			printf("实际值:");
			printf("act als = %.2flux\r\n", ap3216c.als_act);
		}
		usleep(200000); /* 200ms */
	}

	return 0;
}
