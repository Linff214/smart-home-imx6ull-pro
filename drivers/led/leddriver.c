/**
   *********************************************************************************************************
   * @file    leddriver.c 
   * @author  
   * @date    2025/03/09
   * @brief   platform驱动框架实验(无设备树)
   *            当没有设备树时，要通过 struct platform_driver  结构体来描述platform设备。
   *            所以，不仅要编写驱动，还要编写设备。     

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
#include <asm/mach/map.h>
#include <asm/uaccess.h>
#include <asm/io.h>

#define     GPIOLEDDEV_COUNT    1
#define     GPIOLEDDEV_NAME     "led"
#define     LEDOFF              0               
#define     LEDON               1               

/* LED设备结构体 */
struct gpioled_dev{
    dev_t devid;            /* 设备号 */
    int major;              /* 主设备号 */
    int minor;              /* 次设备号 */
    struct cdev cdev;       /* 字符设备 */
    struct class* cls;      /* 类 */
    struct device* dev;     /* 设备 */
    struct device_node* nd; /* LED设备节点 */
    int led_gpio;           /* LED所使用的GPIO的编号 */
};

/* LED设备 */
struct gpioled_dev gpioled;

static int gpioled_open(struct inode *inode, struct file *filp)
{
    filp->private_data = &gpioled;
    return 0;
}

static int gpioled_release(struct inode *inode, struct file *filp)
{
    return 0;
}

static ssize_t gpioled_write(struct file *filp, const char __user *buf,
    size_t count, loff_t *ppos)
{
    uint8_t cmd = -1;
    int ret = -1;
    struct gpioled_dev* dev = (struct gpioled_dev*)filp->private_data;
    ret = copy_from_user(&cmd, buf, count);
    if(ret < 0){
        printk("Failed copy_from_user\r\n");
        return ret;
    }

    if(LEDOFF == cmd)
        gpio_set_value(dev->led_gpio, 1);
    else if(LEDON == cmd)
        gpio_set_value(dev->led_gpio, 0);

    return 0;
}

static ssize_t gpioled_read(struct file *filp, char __user *buf,
    size_t count, loff_t *ppos)
{
    int ret = -1;
    char val = -1;
    struct gpioled_dev* dev = (struct gpioled_dev*)filp->private_data;

    val = gpio_get_value(dev->led_gpio);
    ret = copy_to_user(buf, &val, 1);
    if(ret < 0){
        printk("Failed copy_to_user\r\n");
        return ret;
    }

    return 0;
}

/* LED设备的操作函数集合 */
static const struct file_operations gpioled_ops = {
    .owner      = THIS_MODULE,
	.open		= gpioled_open,
	.release	= gpioled_release,
	.write		= gpioled_write,
    .read       = gpioled_read,
};


/* 当驱动和设备匹配成功后，会执行。用于初始化设备、申请资源、注册中断服务函数等 */
static int leddriver_probe(struct platform_device* pdev)
{
    int ret = -1;

    /* 一、注册字符设备 */
    //1.申请设备号
    gpioled.major = 0;
    if(gpioled.major){      /* 给定了主设备号 */
        gpioled.devid = MKDEV(gpioled.major, 0);
        ret = register_chrdev_region(gpioled.devid, GPIOLEDDEV_COUNT, GPIOLEDDEV_NAME);
    }else{                  /* 没给定主设备号 */ 
        ret = alloc_chrdev_region(&gpioled.devid, 0, GPIOLEDDEV_COUNT, GPIOLEDDEV_NAME);
        gpioled.major = MAJOR(gpioled.devid);
        gpioled.minor = MINOR(gpioled.devid);
    }
    if(ret < 0){
        printk("Failed to allow devid\r\n");
        ret = -EINVAL;
        goto fail_devid;
    }

    //2.添加字符设备
    gpioled.cdev.owner = gpioled_ops.owner;
    cdev_init(&gpioled.cdev, &gpioled_ops);
    ret = cdev_add(&gpioled.cdev, gpioled.devid, GPIOLEDDEV_COUNT);
    if(ret < 0){
        printk("Failed to add cdev\r\n");
        ret = -EINVAL;
        goto fail_cdev;
    }

    /* 二、自动创建设备节点文件 */
    gpioled.cls = class_create(gpioled.cdev.owner, GPIOLEDDEV_NAME);
    if(IS_ERR(gpioled.cls)){
        printk("Failed to create class\r\n");
        ret = PTR_ERR(gpioled.cls);
        goto fail_cls;
    }

    gpioled.dev = device_create(gpioled.cls, NULL, gpioled.devid, NULL, GPIOLEDDEV_NAME);
    if(IS_ERR(gpioled.dev)){
        printk("Failed to create device\r\n");
        ret = PTR_ERR(gpioled.dev);
        goto fail_dev;
    }

    /* 三、LED初始化 */
    //1.获取LED所使用的GPIO编号
    // gpioled.nd = of_find_node_by_path("/gpioled");
    gpioled.nd = pdev->dev.of_node;                   
    if(IS_ERR(gpioled.nd)){
        printk("Failed to find node\r\n");
        ret = PTR_ERR(gpioled.nd);
        goto fail_find_node;
    }

    gpioled.led_gpio = of_get_named_gpio(gpioled.nd, "led-gpios", 0);  //of函数：用于从设备树中获取设备属性
    if(gpioled.led_gpio < 0){
        printk("Failed to get gpio number\r\n");
        ret = -EINVAL;
        goto fail_get_gpio;
    }

    //2.申请GPIO
    ret = gpio_request(gpioled.led_gpio, "led_gpio");
    if(ret < 0){
        printk("Failed to request gpio\r\n");
        goto fail_request_gpio;
    }

    //3.设置GPIO的方向为输出
    ret = gpio_direction_output(gpioled.led_gpio, 1);
    if(ret < 0){
        printk("Failed to set gpio output\r\n");
        goto fail_set_gpio_output;
    }

    //4.设置GPIO的值，默认不点亮LED0
    gpio_set_value(gpioled.led_gpio, 1);

    dev_info(&pdev->dev, "=======led initialized successfully=====\n");

    return 0;

fail_set_gpio_output:
    gpio_free(gpioled.led_gpio);
fail_request_gpio:
fail_get_gpio:
fail_find_node:
    device_destroy(gpioled.cls, gpioled.devid);
fail_dev:
    class_destroy(gpioled.cls);
fail_cls:
    cdev_del(&gpioled.cdev);
fail_cdev:
    unregister_chrdev_region(gpioled.devid, GPIOLEDDEV_COUNT);
fail_devid:
    return ret;
}

/* 当注销驱动或注销设备时，会执行。用于释放资源、注销中断服务函数等 */
static int leddriver_remove(struct platform_device* pdev)
{
    gpio_set_value(gpioled.led_gpio, 1);

    /* 一、释放GPIO */
    gpio_free(gpioled.led_gpio);

    /* 二、删除设备节点文件 */
    //1.摧毁设备
    device_destroy(gpioled.cls, gpioled.devid);

    //2.摧毁类
    class_destroy(gpioled.cls);

    /* 三、注销字符设备 */
    //1.删除字符设备
    cdev_del(&gpioled.cdev);

    //2.释放设备号
    unregister_chrdev_region(gpioled.devid, GPIOLEDDEV_COUNT);

    dev_info(&pdev->dev, "=======led removed=====\n");
    return 0;
}

static struct of_device_id led_match_table[] = {
    {.compatible = "smarthome,gpioled"},
    { /* sentinel */ }
};

static struct platform_driver leddriver = {
    .driver = {
        .name = "imx6ull-led",                      /* 无设备树时，驱动和设备的匹配方式 */
        .of_match_table = led_match_table,          /* 有设备树时，驱动和设备的匹配方式 */
    },
    .probe = leddriver_probe,
    .remove = leddriver_remove,
};

/* 驱动入口函数 */
static int __init leddriver_init(void)
{
    /* 注册platform驱动 */
    return platform_driver_register(&leddriver);
};


/* 驱动出口函数 */
static void __exit leddriver_exit(void)
{
    /* 注销platform驱动 */
    platform_driver_unregister(&leddriver);
}

/* 注册驱动入口函数和出口函数 */
module_init(leddriver_init);
module_exit(leddriver_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Chenghui Wei");