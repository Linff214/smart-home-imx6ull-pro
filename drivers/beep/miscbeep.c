/**
   *********************************************************************************************************
   * @file    miscbeep.c 
   * @author  
   * @date    2025/03/11
   * @brief   MISC驱动实验（学习MISC驱动框架的使用，简化字符设备驱动编写）
   *            MISC驱动框架基于platform驱动框架，所以使用MISC驱动框架需要两步：
   *                1.构建platform驱动框架 
   *                2.构建misc驱动框架  

   *********************************************************************************************************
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
#include <linux/irq.h>
#include <linux/wait.h>
#include <linux/poll.h>
#include <linux/fs.h>
#include <linux/fcntl.h>
#include <linux/platform_device.h>
#include <linux/miscdevice.h>
#include <asm/mach/map.h>
#include <asm/uaccess.h>
#include <asm/io.h>

#define     MISCBEEP_MINOR      MISC_DYNAMIC_MINOR
#define     MISCBEEP_NAME       "miscbeep"
#define     BEEP_ON                 1               /* 打开蜂鸣器  */
#define     BEEP_OFF                0               /* 关闭蜂鸣器  */


/* 蜂鸣器设备结构体 */
struct miscbeep_device{
    int beep_gpio;                      /* gpio编号 */
    struct device_node* nd;             /* 设备节点 */
    struct miscdevice misc_dev;         /* misc设备 */
};

/* 蜂鸣器 */
struct miscbeep_device miscbeep;

static int miscbeep_open(struct inode *inode, struct file *filp)
{
    filp->private_data = &miscbeep;             /* 将文件私有数据指向设备结构体 */
    return 0;
}

static int miscbeep_release(struct inode *inode, struct file *filp)
{
    return 0;
}

static ssize_t miscbeep_write(struct file *filp, const char __user *buf,
    size_t count, loff_t *ppos)
{
    int ret = -1;
    uint8_t val = -1;
    struct miscbeep_device* dev = (struct miscbeep_device*)filp->private_data;

    ret = copy_from_user(&val, buf, count);
    if(ret < 0){
        printk("kernel write failed!\r\n");
        return -EFAULT;
    }

    if(val == BEEP_ON)
        gpio_set_value(dev->beep_gpio, 0);
    else if(val == BEEP_OFF)
        gpio_set_value(dev->beep_gpio, 1);

    return 0;
}

static ssize_t miscbeep_read(struct file *filp, char __user *buf,
    size_t count, loff_t *ppos)
{
    int ret = -1;
    char val = -1;
    struct miscbeep_device* dev = (struct miscbeep_device*)filp->private_data;

    val = gpio_get_value(dev->beep_gpio);
    ret = copy_to_user(buf, &val, 1);
    if(ret < 0){
        printk("Failed copy_to_user\r\n");
        return ret;
    }

    return 0;
}

/* 字符设备操作函数集合 */
static struct file_operations miscbeep_fops = {
    .owner      = THIS_MODULE,
	.open		= miscbeep_open,
	.release	= miscbeep_release,
	.write		= miscbeep_write,
    .read       = miscbeep_read,
};


static int miscbeep_probe(struct platform_device* pdev)
{
    int ret = -1;
    /* 一、注册MISC设备 */
    miscbeep.misc_dev.name = MISCBEEP_NAME;
    miscbeep.misc_dev.minor = MISCBEEP_MINOR;
    miscbeep.misc_dev.fops = &miscbeep_fops;
    ret = misc_register(&miscbeep.misc_dev);
    if(ret < 0){
        printk("Failed to register miscdev\r\n");
        ret = -EINVAL;
        goto fail_misc_register;
    }

    /* 二、初始化蜂鸣器 */
    //1.获取设备节点
    miscbeep.nd = pdev->dev.of_node;
    if(IS_ERR(miscbeep.nd)){
        printk("Failed to get node\r\n");
        ret = PTR_ERR(miscbeep.nd);
        goto fail_dev_node;
    }

    //2.获取gpio
    miscbeep.beep_gpio = of_get_named_gpio(miscbeep.nd, "beep-gpios", 0);
    if(miscbeep.beep_gpio < 0){
        printk("Failed to get gpio num\r\n");
        ret = -EINVAL;
        goto fail_get_gpio;
    }

    //3.申请gpio
    ret = gpio_request(miscbeep.beep_gpio, "beep-gpio");
    if(ret < 0){
        printk("Failed to request gpio\r\n");
        ret = -EINVAL;
        goto fail_request_gpio;
    }

    //4. 设置gpio为输出
    ret = gpio_direction_output(miscbeep.beep_gpio, 1);
    if(ret < 0){
        printk("Failed to set gpio direction\r\n");
        ret = -EINVAL;
        goto fail_set_gpio_direction;
    }

    dev_info(&pdev->dev, "=======beep initialized successfully=====\n");

    return 0;

fail_set_gpio_direction:
    gpio_free(miscbeep.beep_gpio);
fail_request_gpio:
fail_get_gpio:
fail_dev_node:
    ret = misc_deregister(&miscbeep.misc_dev);
    if(ret < 0){
        printk("Failed to deregister miscdev\r\n");
        ret = -EINVAL;
        return ret;
    }
fail_misc_register:
    return ret;
}

static int miscbeep_remove(struct platform_device* pdev)
{
    int ret = -1;
    gpio_set_value(miscbeep.beep_gpio, 1);

    /* 一、释放gpio*/
    gpio_free(miscbeep.beep_gpio);

    /* 二、注销MISC设备 */
    ret = misc_deregister(&miscbeep.misc_dev);
    if(ret < 0){
        printk("Failed to deregister miscdev\r\n");
        ret = -EINVAL;
        return ret;
    }

    dev_info(&pdev->dev, "=======beep removed=====\n");
    return 0;
}

static struct of_device_id beep_of_match_table[] = {
    {.compatible = "smarthome,beep"},
    {},
};

static struct platform_driver miscbeep_driver = {
    .driver = {
        .name = "imx6ull-beep",                     /* 无设备树时，驱动与设备的匹配方式 */
        .of_match_table = beep_of_match_table,      /* 有设备树时，驱动与设备的匹配方式 */
    },
    .probe  = miscbeep_probe,
    .remove = miscbeep_remove
};


/* 驱动入口函数 */
static int __init miscbeep_init(void)
{
    /* 注册platform驱动 */
    return platform_driver_register(&miscbeep_driver);
}


/* 驱动入口函数 */
static void __exit miscbeep_exit(void)
{
    /* 注销platform驱动 */
    platform_driver_unregister(&miscbeep_driver);
}


/* 注册驱动入口和出口函数 */
module_init(miscbeep_init);
module_exit(miscbeep_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Chenghui Wei");

