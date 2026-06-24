/**
   *************************************************************************************************************************
   * @file    ap3216c.c 
   * @author  
   * @date    2025/03/18
   * @brief   ap3216c设备驱动程序(I2C驱动框架)
   *               在此基础上，引入regmap子系统。
   *               使用regmap子系统提供的统一API接口来访问寄存器，从而简化驱动开发，提高代码复用性
   *               
   *               在此基础上，引入IIO子系统
   *               使用IIO子系统提供sysfs接口，应用程序可以直接读取/sysfs/bus/iio/devices/iio:deviceX目录下的文件获取传感器的数据；
   *               也可以往文件中写入数据来配置传感器(量程/分辨率....)
   * 
   *               一、搭建I2C驱动框架          
   *               二、搭建IIO驱动框架
   *               三、搭建Regmap驱动框架
   *            (申请  ——>  初始化  ——>   注册)  (不用时注销)
   * 
   *************************************************************************************************************************
**/
#include <linux/types.h>
#include <linux/kernel.h>
#include <linux/delay.h>
#include <linux/ide.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/errno.h>
#include <linux/gpio.h>
#include <linux/cdev.h>
#include <linux/device.h>
#include <linux/of_gpio.h>
#include <linux/semaphore.h>
#include <linux/timer.h>
#include <linux/i2c.h>
#include <asm/mach/map.h>
#include <asm/uaccess.h>
#include <asm/io.h>
#include <linux/regmap.h>
#include <linux/iio/iio.h>
#include <linux/iio/sysfs.h>
#include <linux/iio/trigger_consumer.h>
#include <linux/iio/buffer.h>
#include <linux/iio/triggered_buffer.h>
#include <linux/unaligned/be_byteshift.h>
#include <linux/iio/trigger.h>
#include "ap3216c_reg.h"

#define         AP3216C_NAME        "ap3216c"

/* ap3216c的扫描元素，ALS + IR + PS */
enum inv_ap3216c_scan {
	INV_AP3216C_SCAN_ALS = 0,
	INV_AP3216C_SCAN_IR,
	INV_AP3216C_SCAN_PS,
};

/* 自定义设备结构体 */
struct ap3216c_dev {
    struct i2c_client* client;              
    struct regmap* regmap;                  /* regmap，用于提供统一接口来操作寄存器 */
    struct regmap_config regmap_config;     /* 用于初始化regmap */
    struct mutex lock;                      /* 互斥锁 */
};


/**
 * als的分辨率(扩大10^6倍之后的)
 * 默认为315000
 */
static int const ap3216c_als_scale[] = { 315000, 78800, 19700, 4900 }; 


/* ap3216c传感器的通道描述 */
static struct iio_chan_spec const ap3216c_channels[] = {
    /* ALS通道(光照强度) */
    {
		.type = IIO_INTENSITY,
        .modified = 1,
        .channel2 = IIO_MOD_LIGHT_CLEAR, 
		.info_mask_separate = BIT(IIO_CHAN_INFO_RAW)
				| BIT(IIO_CHAN_INFO_SCALE),
		.scan_index = INV_AP3216C_SCAN_ALS,
		.scan_type = {
				.sign = 'u',
				.realbits = 16,
				.storagebits = 16,
				.shift = 0,
				.endianness = IIO_LE,   /* 小端序，具体查看ap3216c的datasheet(即数据的低字节存放内存的低地址中) */
			     },
    },

    /* IR通道(红外强度) */
    {
		.type = IIO_INTENSITY,
        .modified = 1,
        .channel2 = IIO_MOD_LIGHT_IR, 
		.info_mask_separate = BIT(IIO_CHAN_INFO_RAW),
        .scan_index = INV_AP3216C_SCAN_IR,
		.scan_type = {
				.sign = 'u',
				.realbits = 10,
				.storagebits = 16,
				.shift = 0,
				.endianness = IIO_LE,
			     },
    },

    /* PS通道(接近距离) */
    {
		.type = IIO_PROXIMITY,
		.info_mask_separate = BIT(IIO_CHAN_INFO_RAW),
		.scan_index = INV_AP3216C_SCAN_PS,
		.scan_type = {
				.sign = 'u',
				.realbits = 10,
				.storagebits = 16,
				.shift = 0,
				.endianness = IIO_LE,
			     },
    },
};

/**
    * @brief            : 读取ap3216c多个寄存器的数据
    * @param  dev       : ap3216c设备
    * @param  reg       : 要读取的寄存器的起始地址
    * @param  buf       : 保存读取到的数据
    * @param  len       : 要读取的寄存器数量
    * @retval           : 负数，失败；0，成功
*/
static int ap3216c_read_regs(struct ap3216c_dev* dev, u8 reg, void* buf, int len)
{
    return regmap_bulk_read(dev->regmap, reg, buf, len);
}

/**
    * @brief            : 向ap3216c多个寄存器写入数据
    * @param  dev       : ap3216c设备
    * @param  reg       : 要写入的寄存器的起始地址
    * @param  buf       : 要写入的数据的起始地址
    * @param  len       : 要写入的寄存器数量
    * @retval           : 负数，失败；0，成功
*/
static int ap3216c_write_regs(struct ap3216c_dev* dev, u8 reg, u8* buf, int len)
{
    return regmap_bulk_write(dev->regmap, reg, buf, len);
}

/**
    * @brief            : 读取ap3216c一个寄存器的数据
    * @param  dev       : ap3216c设备
    * @param  reg       : 要读取的寄存器的地址
    * @retval           : 负数，失败；非负数，读取到的数据
*/
static int ap3216c_read_reg(struct ap3216c_dev* dev, u8 reg)
{
    int data;
    int ret = -1;

    ret = regmap_read(dev->regmap, reg, &data);
    if(ret < 0)
        return -EIO;

    return data;
}

/**
    * @brief            : 向ap3216c的某一个寄存器写入数据
    * @param  dev       : ap3216c设备
    * @param  reg       : 要写入的寄存器的地址
    * @param  val       : 要写入的数据
    * @retval           : 负数，失败；0，成功
*/
static int ap3216c_write_reg(struct ap3216c_dev* dev, u8 reg, u8 val)
{
    return regmap_write(dev->regmap, reg, val);
}

/**
    * @brief            : 设置ap3216c的als的量程(分辨率)
    * @param  dev       : ap3216c设备
    * @param  val2      : 应用程序要写入的数据(扩大10^6之后的)
    * @retval           : 负数，失败；0，成功
*/
static int ap3216c_write_als_scale(struct ap3216c_dev* dev, int val2)
{
    u8 i = 0;
    int ret = -1;
    
    for(i = 0; i < ARRAY_SIZE(ap3216c_als_scale); i++){
        if(val2 == ap3216c_als_scale[i]){
            ret = ap3216c_write_reg(dev, AP3216C_ALSCONFIG, i << 4);
        }
    }

    return ret;
}

/**
    * @brief            : 读取ap3216c的als的原始数据
    * @param  dev       : ap3216c设备
    * @param  val       : 保存读取到的数据
    * @retval           : 负数，失败；IIO_VAL_INT，成功
*/
static int ap3216c_read_als_raw_data(struct ap3216c_dev* dev, int* val)
{
    int ret = -1;
    u8 buf[2] = {0};

    ret = ap3216c_read_regs(dev, AP3216C_ALSDATALOW, buf, 2);
    if(ret < 0)
        return -EIO;

    *val = ((u16)buf[1] << 8) | buf[0];

    return IIO_VAL_INT;
}

/**
    * @brief            : 读取ap3216c的ir的原始数据
    * @param  dev       : ap3216c设备
    * @param  val       : 保存读取到的数据
    * @retval           : 负数，失败；IIO_VAL_INT，成功
*/
static int ap3216c_read_ir_raw_data(struct ap3216c_dev* dev, int* val)
{
    int ret = -1;
    u8 buf[2] = {0};

    ret = ap3216c_read_regs(dev, AP3216C_IRDATALOW, buf, 2);
    if(ret < 0)
        return -EIO;

    *val = ((u16)buf[1] << 2) | (buf[0] & 0x03);

    return IIO_VAL_INT;
}

/**
    * @brief            : 读取ap3216c的ps的原始数据
    * @param  dev       : ap3216c设备
    * @param  val       : 保存读取到的数据
    * @retval           : 负数，失败；IIO_VAL_INT，成功
*/
static int ap3216c_read_ps_raw_data(struct ap3216c_dev* dev, int* val)
{
    int ret = -1;
    u8 buf[2] = {0};

    ret = ap3216c_read_regs(dev, AP3216C_PSDATALOW, buf, 2);
    if(ret < 0)
        return -EIO;

    *val = (((u16)buf[1] & 0x3F) << 4) | (buf[0] & 0x0F);

    return IIO_VAL_INT;
}

/**
    * @brief            : 读取ap3216c的als的分辨率
    * @param  dev       : ap3216c设备
    * @param  val2      : 保存读取到的数据
    * @retval           : 负数，失败；IIO_VAL_INT_PLUS_MICRO，成功
*/
static int ap3216c_read_als_scale(struct ap3216c_dev* dev, int* val2)
{
    int data = -1;

    data = ap3216c_read_reg(dev, AP3216C_ALSCONFIG);
    if(data < 0)
        return -EIO;

    data = (data & 0x30) >> 4;
    *val2 = ap3216c_als_scale[data];

    return IIO_VAL_INT_PLUS_MICRO;
}


/**
    * @brief            : 初始化ap3216c
    * @param  dev       : ap3216c设备
    * @retval           : 负数，失败；0，成功
*/
static int ap3216c_config(struct ap3216c_dev* dev)
{
    int data = -1;

    ap3216c_write_reg(dev, AP3216C_SYSTEMCONG, 0x04);
    mdelay(50);
    ap3216c_write_reg(dev, AP3216C_SYSTEMCONG, 0x03);
    data = ap3216c_read_reg(dev, AP3216C_SYSTEMCONG);
    if(0x03 == data){
        // printk("AP3216C init success!\r\n");
        return 0;
    }

    return -EFAULT;
}

/**
    * @brief            : 当读取sysfs中的文件的时候，最终就会调用此函数。
    * 					  此函数首先会判断读取的是哪种类型的数据，然后从传感器寄存器中读取数据，
    *                     最后上传给应用程序。
    * @param indio_dev  : iio_dev(struct iio_dev *indio_dev)
    * @param chan   	: 通道
    * @param val   	    : 读取的值，如果是小数值的话，val是整数部分。
    * @param val2   	: 读取的值，如果是小数值的话，val2是小数部分(扩大N倍后的值)。
    * @param mask   	: 掩码，用于判断数据类型(原始值/校准值/分辨率/偏移量....)
    * @retval           : 0或正数，成功；负数，错误
  */
 static int ap3216c_read_raw(struct iio_dev *indio_dev,
    struct iio_chan_spec const *chan, int* val, int* val2, long mask)
{
    int ret = -1;
    struct ap3216c_dev* dev = iio_priv(indio_dev);
    switch (mask)
    {
        case IIO_CHAN_INFO_RAW:                 /* 一、原始数据 */
            switch (chan->type) 
            {
                case IIO_INTENSITY:                     /* 1.强度 */
                    switch (chan->channel2){
                        case IIO_MOD_LIGHT_CLEAR:        /* 1.1 ALS(光照强度) */   
                            mutex_lock(&dev->lock);
                            ret = ap3216c_read_als_raw_data(dev, val);
                            mutex_unlock(&dev->lock);
                            return ret;  /* 读取成功后，返回IIO_VAL_INT。告诉APP实际值为 val */
                        case IIO_MOD_LIGHT_IR:          /* 1.2 IR(红外强度) */
                            mutex_lock(&dev->lock);
                            ret = ap3216c_read_ir_raw_data(dev, val);
                            mutex_unlock(&dev->lock);
                            return ret;  /* 读取成功后，返回IIO_VAL_INT。告诉APP实际值为 val */
                        default:
                            return -EINVAL;
                    }
                case IIO_PROXIMITY:             /* 3.PS(接近距离) */
                    mutex_lock(&dev->lock);
                    ret = ap3216c_read_ps_raw_data(dev, val);
                    mutex_unlock(&dev->lock);
                    return ret;  /* 读取成功后，返回IIO_VAL_INT。告诉APP实际值为 val */
                default:
                    return -EINVAL;
            }
        case IIO_CHAN_INFO_SCALE:                /* 二、分辨率 */
            switch (chan->type)
            {
                case IIO_INTENSITY:
                    switch (chan->channel2)
                    {
                        case IIO_MOD_LIGHT_CLEAR:        /* als的分辨率 */
                            mutex_lock(&dev->lock);
                            *val = 0;
                            ret = ap3216c_read_als_scale(dev, val2);
                            mutex_unlock(&dev->lock);
                            return ret;  /* 读取成功的话，返回IIO_VAL_INT_PLUS_MICRO。告诉APP实际值为 val + val2/10^6 */
                        default:
                            return -EINVAL;
                    }
                default:
                    return -EINVAL;
            }
        default:
            return -EINVAL;
    }
}

/**
    * @brief            : 当向sysfs中的文件写入数据的时候，最终就会调用此函数。
    * 					  此函数首先会判断要写入的是哪种类型的数据，
    *                     然后将应用程序传递的值写入到传感器的寄存器中。
    *                     该函数一般用于设置传感器的量程(分辨率)
    * @param indio_dev  : iio_dev(struct iio_dev *indio_dev)
    * @param chan   	: 通道
    * @param val   	    : 要写入的值，如果是小数值的话，val是整数部分。
    * @param val2   	: 要写入的值，如果是小数值的话，val2是小数部分(扩大N倍后的值)。
    * @param mask   	: 掩码，用于判断数据类型(原始值/校准值/分辨率/偏移量....)
    * @retval           : 0，成功；负数，错误
  */
 static int ap3216c_write_raw(struct iio_dev *indio_dev,
    struct iio_chan_spec const *chan, int val, int val2, long mask)
{
    int ret = -1;
    struct ap3216c_dev* dev = iio_priv(indio_dev);

    switch (mask)
    {
        case IIO_CHAN_INFO_SCALE:
            switch (chan->type)
            {
                case IIO_INTENSITY:
                    switch (chan->channel2)
                    {
                        case IIO_MOD_LIGHT_CLEAR:        
                            mutex_lock(&dev->lock);    
                            ret = ap3216c_write_als_scale(dev, val2);
                            mutex_unlock(&dev->lock);
                            return ret;
                        default:
                            return -EINVAL;
                    }
                default:
                    return -EINVAL;
            }
        default:
            return -EINVAL;
    }
}

/**
    * @brief            : 当向sysfs中的文件写入数据的时候，首先会调用此函数，然后才会调用write_raw函数。
    * 					  此函数用于用于设置用户空间向内核空间写入的数据格式
    *                     比如，我们在用户空间操作sysfs来设置传感器的分辨率，分辨率一般都是小数，
    *                     那么小数传递到内核空间应该扩大多少倍，就是函数的工作。
    * @param indio_dev  : iio_dev(struct iio_dev *indio_dev)
    * @param chan   	: 通道
    * @param mask   	: 掩码，用于判断数据类型(原始值/校准值/分辨率/偏移量....)
    * @retval           : 0，成功；负数，错误
  */
 static int ap3216c_write_raw_get_fmt(struct iio_dev *indio_dev, 
    struct iio_chan_spec const *chan, long mask)
{
    switch (mask)
    {
        case IIO_CHAN_INFO_SCALE:
            switch (chan->type)
            {
                case IIO_INTENSITY:
                    switch (chan->channel2)
                    {
                        case IIO_MOD_LIGHT_CLEAR:        
                            return IIO_VAL_INT_PLUS_MICRO;
                        default:
                            return IIO_VAL_INT;
                    }
                default:
                    return IIO_VAL_INT;
            }
        default:
            return IIO_VAL_INT;
    }
}


/* ap3216c传感器的操作函数集 */
static struct iio_info ap3216c_info = {
    .driver_module = THIS_MODULE,
    .read_raw = ap3216c_read_raw,
    .write_raw = ap3216c_write_raw,
    .write_raw_get_fmt = ap3216c_write_raw_get_fmt,
};

/**
 * 当驱动和设备匹配成功后，此函数会执行
 * 此函数主要用于申请资源、注册中断服务函数、初始化设备等
 */
static int ap3216c_probe(struct i2c_client* cilent, const struct i2c_device_id* id)
{
    int ret = -1;
    struct ap3216c_dev* dev;
    struct iio_dev* indio_dev;

    /* 一、搭建IIO驱动框架 */
    //1.申请iio_dev以及自定义设备dev
    indio_dev = devm_iio_device_alloc(&cilent->dev, sizeof(*dev));
    if(IS_ERR(indio_dev)){
        printk("Failed to allocate iio_dev\r\n");
        ret = PTR_ERR(indio_dev);
        goto fail_iio;
    }

    dev = iio_priv(indio_dev);
    i2c_set_clientdata(cilent, indio_dev);
    dev->client = cilent;
    mutex_init(&dev->lock);

    //2.初始化iio_dev，重点是iio_dev中的iio_chan_spec以及iio_info
    indio_dev->dev.parent = &cilent->dev;  
    indio_dev->name = AP3216C_NAME;
    indio_dev->modes = INDIO_DIRECT_MODE;                       /* INDIO_DIRECT_MODE，直接提供sysfs接口 */
    indio_dev->channels = ap3216c_channels;                     /* iio设备的通道 !!!*/
    indio_dev->num_channels = ARRAY_SIZE(ap3216c_channels);     /* iio设备的通道数量 */
    indio_dev->info = &ap3216c_info;                            /* iio设备的操作函数集 !!! */

    //3.注册iio_dev
    ret = iio_device_register(indio_dev);
    if(ret < 0){
        printk("Failed to register iio_dev\r\n");
        ret = -EFAULT;
        goto fail_iio;
    }

    /* 二、搭建regmap驱动框架 */
    //1.初始化regmap_config
    dev->regmap_config.reg_bits = 8;        /* 寄存器地址长度，单位为bit */
    dev->regmap_config.val_bits = 8;        /* 寄存器的值的长度，单位为bit */

    //2.申请并初始化针对i2的regmap
    dev->regmap = regmap_init_i2c(dev->client, &dev->regmap_config);
    if(IS_ERR(dev->regmap)){
        printk("Failed to init regmap\r\n");
        ret = PTR_ERR(dev->regmap);
        goto fail_regmap;
    }

    /* 三、初始化ap3216c */
    ret = ap3216c_config(dev);
    if(ret < 0){
        printk("Failed to init ap3216c\r\n");
        ret = -EFAULT;
        goto fail_ap3216c;
    }

    dev_info(&cilent->dev, "=======ap3216c initialized successfully=====\n");

    return 0;

fail_ap3216c:
    regmap_exit(dev->regmap);
fail_regmap:
    iio_device_unregister(indio_dev);
fail_iio:
    return ret;
}


/**
 * 当注销驱动或注销设备时，此函数会执行
 * 此函数主要用于释放资源、注销中断服务函数、注销设备等
 */
static int ap3216c_remove(struct i2c_client* cilent)
{
    struct ap3216c_dev* dev;
    struct iio_dev* indio_dev;

    indio_dev = i2c_get_clientdata(cilent);
    dev = iio_priv(indio_dev);

    /* 释放regmap */
    regmap_exit(dev->regmap);

    /* 注销iio_dev */
    iio_device_unregister(indio_dev);


    dev_info(&cilent->dev, "=======ap3216c removed=====\n");
    return 0;
}


/* 无设备树时的匹配表 */
static const struct i2c_device_id ap3216c_id[] = {
	{ "ap3216c", 0 },
	{ }
};

/* 有设备树时的匹配表 */
static const struct of_device_id ap3216c_of_match[] = {
	{ .compatible = "lsc,ap3216c", },
	{},
};


/* 定义i2c_driver并初始化 */
static struct i2c_driver ap3216c_driver = {
    .driver = {
        .name = "ap3216c",
        .of_match_table = ap3216c_of_match,
    },
    .probe = ap3216c_probe,
    .remove = ap3216c_remove,
    .id_table = ap3216c_id,
};

/* 驱动入口函数 */
static int __init ap3216c_init(void)
{
    return i2c_add_driver(&ap3216c_driver);
}


/* 驱动出口函数 */
static void __exit ap3216c_exit(void)
{
    i2c_del_driver(&ap3216c_driver);
}

/* 注册驱动入口函数和出口函数 */
module_init(ap3216c_init);
module_exit(ap3216c_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Chenghui Wei");