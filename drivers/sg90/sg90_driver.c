/**
   *********************************************************************************************************
   * @file    sg90_driver.c 
   * @author  
   * @date    2025/03/28
   * @brief   sg90驱动      (Platform驱动框架 + 字符设备驱动框架 + PWM子系统)
   * 
   *                    0.5ms   0°
   *                    1.0ms   45°
   *                    1.5ms   90°
   *                    2.0ms   145°
   *                    2.5ms   180°
   * 
   *           注意：sg90属于模拟舵机，只有源源不断提供周期性脉冲信号，才能转动
   *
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
#include <linux/pwm.h>
#include <linux/platform_device.h>
#include <asm/mach/map.h>
#include <asm/uaccess.h>
#include <asm/io.h>

#define     SG90DEV_COUNT    1
#define     SG90DEV_NAME     "sg90"

/* SG90设备结构体 */
struct sg90_dev{
    dev_t devid;                /* 设备号 */
    int major;                  /* 主设备号 */
    int minor;                  /* 次设备号 */
    struct cdev cdev;           /* 字符设备 */
    struct class* cls;          /* 类 */
    struct device* dev;         /* 设备 */
    struct pwm_device* pwm;     /* pwm设备 */
};

/* sg90 */
struct sg90_dev sg90;

static int sg90_open(struct inode *inode, struct file *filp)
{
    filp->private_data = &sg90;

#if 0
    //设置pwm的极性
    pwm_set_polarity(sg90.pwm, PWM_POLARITY_NORMAL);

    //设置sg90默认的占空比、周期
    pwm_config(sg90.pwm, 500000, 20000000);

    //使能pwm
    pwm_enable(sg90.pwm);
#endif

    return 0;
}

static int sg90_release(struct inode *inode, struct file *filp)
{ 
#if 0
    struct sg90_dev* dev = filp->private_data;
    pwm_config(dev->pwm, 500000, 20000000);
#endif 

    return 0;
}

/* 设置pwm的占空比，以设置sg90的角度 */
static ssize_t sg90_write(struct file *filp, const char __user *buf,
    size_t size, loff_t *ppos)
{
    int ret = -1;
    u8 angle  = 0;      /* 0 ~ 180 */
    struct sg90_dev* dev = filp->private_data;

    ret = copy_from_user(&angle, buf, size);
    // printk("angle = %d\r\n", angle);
    if(ret < 0){
        printk("Failed to copy from user\r\n");
        return -EFAULT;
    }
    pwm_config(dev->pwm, 500000+angle*100000/9, 20000000);

    return 0;
}


/**
 * 获取pwm的占空比，以获取sg90的角度
 * 但是在内核中不支持浮点运算，所以我们只获取占空比，在APP中去计算角度
 */
static ssize_t sg90_read(struct file *filp, char __user *buf,
    size_t size, loff_t *ppos)
{
    int ret = -1;
    int duty_cycle = 0;
    struct sg90_dev* dev = filp->private_data;

    duty_cycle = pwm_get_duty_cycle(dev->pwm);
    // printk("duty cycle = %d\r\n", duty_cycle);
    ret = copy_to_user(buf, &duty_cycle, 4);
    if(ret < 0){
        printk("Failed to copy to user\r\n");
        return -EFAULT;
    }

#if 0
    angle = 90 * ((ret - 500000) / 1000000.0);
    printk("angle = %d\r\n", angle);
    ret = copy_to_user(buf, &angle, 1);
    if(ret < 0){
        printk("Failed to copy to user\r\n");
        return -EFAULT;
    }
#endif

    return 0;
}

/* sg90设备的操作函数集合 */
static const struct file_operations sg90_ops = {
    .owner      = THIS_MODULE,
	.open		= sg90_open,
	.release	= sg90_release,
	.write		= sg90_write,
    .read       = sg90_read,
};

/* 当驱动和设备匹配成功后，会执行。用于初始化设备、申请资源、注册中断服务函数等 */
static int sg90_driver_probe(struct platform_device* pdev)
{
    int ret = -1;

    /* 一、注册字符设备 */
    //1.申请设备号
    sg90.major = 0;
    if(sg90.major){      /* 给定了主设备号 */
        sg90.devid = MKDEV(sg90.major, 0);
        ret = register_chrdev_region(sg90.devid, SG90DEV_COUNT, SG90DEV_NAME);
    }else{                  /* 没给定主设备号 */ 
        ret = alloc_chrdev_region(&sg90.devid, 0, SG90DEV_COUNT, SG90DEV_NAME);
        sg90.major = MAJOR(sg90.devid);
        sg90.minor = MINOR(sg90.devid);
    }
    if(ret < 0){
        printk("Failed to allow devid\r\n");
        ret = -EINVAL;
        goto fail_devid;
    }
    // printk("sg90 major = %d, minor = %d\r\n", sg90.major, sg90.minor);

    //2.添加字符设备
    sg90.cdev.owner = sg90_ops.owner;
    cdev_init(&sg90.cdev, &sg90_ops);
    ret = cdev_add(&sg90.cdev, sg90.devid, SG90DEV_COUNT);
    if(ret < 0){
        printk("Failed to add cdev\r\n");
        ret = -EINVAL;
        goto fail_cdev;
    }

    /* 二、自动创建设备节点文件 */
    sg90.cls = class_create(sg90.cdev.owner, SG90DEV_NAME);
    if(IS_ERR(sg90.cls)){
        printk("Failed to create class\r\n");
        ret = PTR_ERR(sg90.cls);
        goto fail_cls;
    }

    sg90.dev = device_create(sg90.cls, NULL, sg90.devid, NULL, SG90DEV_NAME);
    if(IS_ERR(sg90.dev)){
        printk("Failed to create device\r\n");
        ret = PTR_ERR(sg90.dev);
        goto fail_dev;
    }

    /* 三、初始化SG90 */
    sg90.pwm = devm_of_pwm_get(&pdev->dev, pdev->dev.of_node, NULL);
    if(IS_ERR(sg90.pwm)){
        printk("Failed to get pwm device\r\n");
        ret = PTR_ERR(sg90.pwm);
        goto fail_pwm;
    }

    //设置pwm的极性
    pwm_set_polarity(sg90.pwm, PWM_POLARITY_NORMAL);

    //设置sg90默认的占空比、周期
    pwm_config(sg90.pwm, 500000, 20000000);

    pwm_enable(sg90.pwm);

    dev_info(&pdev->dev, "=======sg90 initialized successfully=====\n");

    return 0;

fail_pwm:
    device_destroy(sg90.cls, sg90.devid);
fail_dev:
    class_destroy(sg90.cls);
fail_cls:
    cdev_del(&sg90.cdev);
fail_cdev:
    unregister_chrdev_region(sg90.devid, SG90DEV_COUNT);
fail_devid:
    return ret;
}

/* 当注销驱动或注销设备时，会执行。用于释放资源、注销中断服务函数等 */
static int sg90_driver_remove(struct platform_device* pdev)
{
    /* 一、关闭pwm */
    pwm_disable(sg90.pwm);    

    /* 二、删除设备节点文件 */
    //1.摧毁设备
    device_destroy(sg90.cls, sg90.devid);

    //2.摧毁类
    class_destroy(sg90.cls);

    /* 三、注销字符设备 */
    //1.删除字符设备
    cdev_del(&sg90.cdev);

    //2.释放设备号
    unregister_chrdev_region(sg90.devid, SG90DEV_COUNT);


    dev_info(&pdev->dev, "=======sg90 removed=====\n");
    return 0;
}

static struct of_device_id sg90_match_table[] = {
    {.compatible = "smarthome,sg90"},
    { /* sentinel */ }
};

/* 定义并初始化platform_driver */
static struct platform_driver sg90_driver = {
    .driver = {
        .name = "sg90",                              /* 无设备树时，驱动和设备的匹配方式 */
        .of_match_table = sg90_match_table,          /* 有设备树时，驱动和设备的匹配方式 */
    },
    .probe = sg90_driver_probe,
    .remove = sg90_driver_remove,
};

/* 驱动入口函数 */
static int __init sg90_driver_init(void)
{
    /* 注册platform驱动 */
    return platform_driver_register(&sg90_driver);
};

/* 驱动出口函数 */
static void __exit sg90_driver_exit(void)
{
    /* 注销platform驱动 */
    platform_driver_unregister(&sg90_driver);
}

/* 注册驱动入口函数和出口函数 */
module_init(sg90_driver_init);
module_exit(sg90_driver_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Chenghui Wei");