/**
   *********************************************************************************************************
   * @file    beep.c 
   * @author  
   * @date    2024/02/23
   * @brief   使用pinctrl子系统和gpio子系统，编写蜂鸣器驱动程序
   *           1.在设备树文件中添加蜂鸣器设备节点
   *                1.1 必须添加一个属性来描述蜂鸣器所使用的PIN的配置信息          比如：pinctrl-0 = <&pinctrl_beep>;
   *                1.2 必须添加一个属性来描述蜂鸣器所使用的是哪一个GPIO           比如：beep-gpios = <&gpio5 1 GPIO_ACTIVE_LOW>;
   *           2.搭建字符设备驱动框架
   *           3.在驱动文件中获取GPIO的编号，然后使用gpio相关API函数完成驱动编写
   
   *********************************************************************************************************
**/
#include <linux/types.h>
#include <linux/kernel.h>
#include <linux/delay.h>
#include <linux/device.h>
#include <linux/ide.h>
#include <linux/io.h>
#include <linux/of.h>
#include <linux/of_gpio.h>
#include <linux/of_address.h>
#include <linux/of_irq.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/errno.h>
#include <linux/gpio.h>
#include <linux/cdev.h>
#include <asm/mach/map.h>
#include <asm/uaccess.h>
#include <asm/io.h>

#define     BEEP_DEV_COUNT          1               /* 蜂鸣器设备数量 */
#define     BEEP_DEV_NAME           "beep"          /* 蜂鸣器设备名称 */
#define     BEEP_ON                 1               /* 打开蜂鸣器  */
#define     BEEP_OFF                0               /* 关闭蜂鸣器  */


/* 蜂鸣器设备结构体 */
struct beep_dev {
    dev_t devid;                /* 设备号 */
    int major;                  /* 主设备号 */
    int minor;                  /* 次设备号 */
    struct cdev cdev;           /* 字符设备 */
    struct class* cls;          /* 类 */
    struct device* dev;         /* 设备 */
    struct device_node* nd;     /* 设备节点 */
    int gpio_num;               /* GPIO编号 */

};

/* 蜂鸣器设备 */
struct beep_dev beep;

static int beep_open(struct inode *inode, struct file *filp)
{
    filp->private_data = &beep;             /* 将文件私有数据指向设备结构体 */
    return 0;
}

static int beep_release(struct inode *inode, struct file *filp)
{
    // struct beep_dev* dev = (struct beep_dev*)filp->private_data;
    return 0;
}

static ssize_t beep_write(struct file *filp, const char __user *buf,
    size_t count, loff_t *ppos)
{
    int ret = -1;
    uint8_t val = -1;
    // struct beep_dev* dev = (struct beep_dev*)filp->private_data;

    ret = copy_from_user(&val, buf, count);
    if(ret < 0){
        printk("kernel write failed!\r\n");
        return -EFAULT;
    }

    if(val == BEEP_ON)
        gpio_set_value(beep.gpio_num, 0);
    else if(val == BEEP_OFF)
        gpio_set_value(beep.gpio_num, 1);

    return 0;
}

/* 蜂鸣器设备的操作函数集合 */
static const struct file_operations beep_ops = {
    .owner      = THIS_MODULE,
	.open		= beep_open,
	.release	= beep_release,
	.write		= beep_write,
};

/* 驱动入口函数 */
static int __init beep_init(void)
{
    int ret = -1;

    /* 一、注册字符设备 */
    //1.申请设备号
    beep.major = 0;
    if(beep.major){             /* 给定了主设备号 */
        beep.devid = MKDEV(beep.major, 0);
        ret = register_chrdev_region(beep.devid, BEEP_DEV_COUNT, BEEP_DEV_NAME);

    }else{                      /* 未给定主设备号 */
        ret = alloc_chrdev_region(&beep.devid, 0, BEEP_DEV_COUNT, BEEP_DEV_NAME);
        beep.major = MAJOR(beep.devid);
        beep.minor = MINOR(beep.devid);
    }
    if(ret < 0){
        printk("Failed to allow devid\r\n");
        ret = -EINVAL;
        goto fail_devid;
    }
    printk("beep major = %d, minor = %d\r\n", beep.major, beep.minor);

    //2.添加字符设备
    beep.cdev.owner = beep_ops.owner;
    cdev_init(&beep.cdev, &beep_ops);
    ret = cdev_add(&beep.cdev, beep.devid, BEEP_DEV_COUNT);
    if(ret < 0){
        printk("Failed to add cdev\r\n");
        ret = -EINVAL;
        goto fail_cdev;
    }

    /* 二、自动创建设备节点文件 */
    //1.创建类
    beep.cls = class_create(beep.cdev.owner, BEEP_DEV_NAME);
    if(IS_ERR(beep.cls)){
        printk("Failed to create class\r\n");
        ret = PTR_ERR(beep.cls);
        goto fail_cls;
    }

    //2.创建设备
    beep.dev = device_create(beep.cls, NULL, beep.devid, NULL, BEEP_DEV_NAME);
    if(IS_ERR(beep.dev)){
        printk("Failed to create device\r\n");
        ret = PTR_ERR(beep.dev);
        goto fail_dev;
    }

    /* 三、蜂鸣器初始化 */
    //1.获取蜂鸣器所使用的GPIO的编号
    beep.nd = of_find_node_by_path("/beep");
    if(IS_ERR(beep.nd)){
        printk("Failed to find node\r\n");
        ret = PTR_ERR(beep.nd);
        goto fail_find_node;
    }

    beep.gpio_num = of_get_named_gpio(beep.nd, "beep-gpios", 0);
    if(beep.gpio_num < 0){
        printk("Failed to get gpio num\r\n");
        ret = -EINVAL;
        goto fail_get_gpio;
    }
    printk("beep gpio number = %d\r\n", beep.gpio_num);

    //2.申请GPIO
    ret = gpio_request(beep.gpio_num, "beep-gpio");
    if(ret < 0){
        printk("Failed to request gpio\r\n");
        ret = -EINVAL;
        goto fail_request_gpio;
    }

    //3.设置GPIO为输出
    ret = gpio_direction_output(beep.gpio_num, 1);
    if(ret < 0){
        printk("Failed to set gpio output\r\n");
        ret = -EINVAL;
        goto fail_set_gpio;
    }

    //4.设置GPIO输出0，蜂鸣器默认不叫
    gpio_set_value(beep.gpio_num, 1);

    return 0;

fail_set_gpio:
    gpio_free(beep.gpio_num);
fail_request_gpio:
fail_get_gpio:
fail_find_node:
    device_destroy(beep.cls, beep.devid);
fail_dev:
    class_destroy(beep.cls);
fail_cls:
    cdev_del(&beep.cdev);
fail_cdev:
    unregister_chrdev_region(beep.devid, BEEP_DEV_COUNT);
fail_devid:
    return ret;
}

/* 驱动出口函数 */
static void __exit beep_exit(void)
{
    gpio_set_value(beep.gpio_num, 1);

    /* 一、释放GPIO */
    gpio_free(beep.gpio_num);

    /* 二、删除设备节点文件 */
    //1.摧毁设备
    device_destroy(beep.cls, beep.devid);

    //2.摧毁类
    class_destroy(beep.cls);

    /* 三、注销字符设备 */
    //1.删除字符设备
    cdev_del(&beep.cdev);

    //2.释放设备号
    unregister_chrdev_region(beep.devid, BEEP_DEV_COUNT);
}


/* 注册驱动入口与出口函数 */
module_init(beep_init);
module_exit(beep_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Chenghui Wei");