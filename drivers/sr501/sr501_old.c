/**
   *********************************************************************************************************
   * @file    sr501.c 
   * @author  
   * @date    2025/04/06
   * @brief   sr504驱动程序     platform驱动框架 + misc驱动框架(字符设备驱动框架) + 中断 + 异步IO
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
#include <linux/platform_device.h>
#include <linux/miscdevice.h>
#include <asm/mach/map.h>
#include <asm/uaccess.h>
#include <asm/io.h>

#define     SR501_MINOR             MISC_DYNAMIC_MINOR
#define     SR501_NAME              "sr501"


/* 自定义设备结构体 */
struct sr501_dev{
    int sr501_gpio;                     /* gpio编号 */
    int irq;                            /* 中断号 */
    struct device_node* nd;             /* 设备节点 */
    struct miscdevice misc_dev;         /* misc设备 */
    struct fasync_struct *async_queue;  /* 异步通知结构体 */
    struct timer_list timer;            /* 定义一个定时器 */
};

/* sr501 */
struct sr501_dev sr501;

static int sr501_fasync(int fd, struct file* filp, int on)
{
    struct sr501_dev* dev = (struct sr501_dev*)filp->private_data;

    return fasync_helper(fd, filp, on, &dev->async_queue);
}

static int sr501_open(struct inode *inode, struct file *filp)
{
    filp->private_data = &sr501;             /* 将文件私有数据指向设备结构体 */
    return 0;
}

static int sr501_release(struct inode *inode, struct file *filp)
{
    return sr501_fasync(-1, filp, 0);
}

static ssize_t sr501_read(struct file *filp, char __user *buf,
    size_t size, loff_t *ppos)
{
    int ret;
    u8 value;
    struct sr501_dev* dev = (struct sr501_dev*)filp->private_data;

    value = gpio_get_value(dev->sr501_gpio);
    ret = copy_to_user(buf, &value, size);
    if(ret < 0){
        printk("Failed copy_to_user\r\n");
        ret = -EIO;
        return ret;
    }

    return 0;
}

/* sr501的中断服务函数 */
static irqreturn_t sr501_handler(int irq, void* arg)
{
    struct sr501_dev* dev = (struct sr501_dev*)arg;

    /* 重启定时器 */
    mod_timer(&dev->timer, dev->timer.expires);                 

    return IRQ_RETVAL(IRQ_HANDLED);
}

/* 定时器处理函数 */
static void timer_func(unsigned long arg)
{
    struct sr501_dev* dev = (struct sr501_dev*)arg;

    /* 当设备可操作时，驱动程序向应用程序发送SIGIO信号 */
    if(dev->async_queue){
        kill_fasync(&dev->async_queue, SIGIO, POLL_IN);
    }  
}

/* 字符设备操作函数集合 */
static struct file_operations sr501_fops = {
    .owner      = THIS_MODULE,
	.open		= sr501_open,
	.release	= sr501_release,
	.read       = sr501_read,
    .fasync     = sr501_fasync,
};


/* 初始化sr501 */
static int sr501_init(struct sr501_dev* dev)
{
    int ret = -1;

    /* 一、IO初始化 */
    //1.获取设备节点
    dev->nd = of_find_node_by_path("/sr501");
    if(IS_ERR(dev->nd)){
        printk("Failed to get node\r\n");
        ret = PTR_ERR(dev->nd);
        goto fail_dev_node;
    }
    
    //2.获取gpio
    dev->sr501_gpio = of_get_named_gpio(dev->nd, "sr501-gpios", 0);
    if(dev->sr501_gpio < 0){
        printk("Failed to get gpio num\r\n");
        ret = -EINVAL;
        goto fail_get_gpio;
    }

    //3.申请gpio
    ret = gpio_request(dev->sr501_gpio, "sr501-gpio");
    if(ret < 0){
        printk("Failed to request gpio\r\n");
        ret = -EINVAL;
        goto fail_request_gpio;
    }

    //4. 设置gpio为输出
    ret = gpio_direction_input(dev->sr501_gpio);
    if(ret < 0){
        printk("Failed to set gpio direction\r\n");
        ret = -EINVAL;
        goto fail_set_gpio_direction;
    }

    /* 二、中断初始化 */
    //1.获取中断号
    dev->irq = gpio_to_irq(dev->sr501_gpio);
    
    //2.注册中断服务函数
    ret = request_irq(dev->irq, sr501_handler, IRQ_TYPE_EDGE_BOTH, "sr501", dev);
    if(ret < 0){
        printk("Failed to request irq\r\n");
        ret = -EINVAL;
        goto fail_request_irq;
    }

    return 0;

fail_request_irq:
fail_set_gpio_direction:
    gpio_free(dev->sr501_gpio);
fail_request_gpio:
fail_get_gpio:
fail_dev_node:
    return ret;
}

static int sr501_probe(struct platform_device* pdev)
{
    int ret = -1;
    /* 一、注册MISC设备 */
    sr501.misc_dev.name = SR501_NAME;
    sr501.misc_dev.minor = SR501_MINOR;
    sr501.misc_dev.fops = &sr501_fops;
    ret = misc_register(&sr501.misc_dev);
    if(ret < 0){
        printk("Failed to register miscdev\r\n");
        ret = -EINVAL;
        goto fail_misc_register;
    }

    /* 二、初始化sr504 */
    ret = sr501_init(&sr501);
    if(ret < 0){
        printk("Failed to init sr501\r\n");
        ret = -EFAULT;
        goto fail_init;
    }

    init_timer(&sr501.timer);
    sr501.timer.function = timer_func;
    sr501.timer.data = (unsigned long)&sr501;
    sr501.timer.expires = jiffies + msecs_to_jiffies(200);         /* 定时时间200ms */

    dev_info(&pdev->dev, "=======sr501 initialized successfully=====\n");

    return 0;

fail_init:
    ret = misc_deregister(&sr501.misc_dev);
    if(ret < 0){
        printk("Failed to deregister miscdev\r\n");
        ret = -EINVAL;
        return ret;
    }
fail_misc_register:
    return ret;
}

static int sr501_remove(struct platform_device* pdev)
{
    int ret = -1;

    /* 一、释放中断和gpio*/
    free_irq(sr501.irq, &sr501);
    gpio_free(sr501.sr501_gpio);

    /* 二、注销MISC设备 */
    ret = misc_deregister(&sr501.misc_dev);
    if(ret < 0){
        printk("Failed to deregister miscdev\r\n");
        ret = -EINVAL;
        return ret;
    }

    return 0;
}

static struct of_device_id beep_of_match_table[] = {
    {.compatible = "smarthome,sr501"},
    {},
};

static struct platform_driver relay_driver = {
    .driver = {
        .name = "sr501",                     /* 无设备树时，驱动与设备的匹配方式 */
        .of_match_table = beep_of_match_table,      /* 有设备树时，驱动与设备的匹配方式 */
    },
    .probe  = sr501_probe,
    .remove = sr501_remove
};

module_platform_driver(relay_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Chenghui Wei");

