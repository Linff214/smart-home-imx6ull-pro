/**
   *********************************************************************************************************
   * @file    relay.c 
   * @author  
   * @date    2025/04/06
   * @brief   继电器驱动程序，与led和beep驱动程序类型，本质就是操作gpio
   *            platform驱动框架 + misc驱动框架(字符设备驱动框架)         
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

#define     RELAY_MINOR             MISC_DYNAMIC_MINOR
#define     RELAY_NAME              "relay"
#define     RELAY_ON                 1               /* 打开继电器  */
#define     RELAY_OFF                0               /* 关闭继电器  */


/* 继电器设备结构体 */
struct relay_dev{
    int relay_gpio;                     /* gpio编号 */
    struct device_node* nd;             /* 设备节点 */
    struct miscdevice misc_dev;         /* misc设备 */
};

/* 继电器 */
struct relay_dev relay;

static int relay_open(struct inode *inode, struct file *filp)
{
    filp->private_data = &relay;             /* 将文件私有数据指向设备结构体 */
    return 0;
}

static int relay_release(struct inode *inode, struct file *filp)
{
    return 0;
}

static ssize_t relay_write(struct file *filp, const char __user *buf,
    size_t size, loff_t *ppos)
{
    int ret = -1;
    uint8_t val = -1;
    struct relay_dev* dev = (struct relay_dev*)filp->private_data;

    ret = copy_from_user(&val, buf, size);
    if(ret < 0){
        printk("kernel write failed!\r\n");
        return -EFAULT;
    }

    if(val == RELAY_ON)
        gpio_set_value(dev->relay_gpio, 1);
    else if(val == RELAY_OFF)
        gpio_set_value(dev->relay_gpio, 0);

    return 0;
}

static ssize_t relay_read(struct file *filp, char __user *buf,
    size_t count, loff_t *ppos)
{
    int ret = -1;
    char val = -1;
    struct relay_dev* dev = (struct relay_dev*)filp->private_data;

    val = gpio_get_value(dev->relay_gpio);
    ret = copy_to_user(buf, &val, 1);
    if(ret < 0){
        printk("Failed copy_to_user\r\n");
        return ret;
    }

    return 0;
}

/* 字符设备操作函数集合 */
static struct file_operations relay_fops = {
    .owner      = THIS_MODULE,
	.open		= relay_open,
	.release	= relay_release,
	.write		= relay_write,
    .read       = relay_read,
};

static int relay_probe(struct platform_device* pdev)
{
    int ret = -1;
    /* 一、注册MISC设备 */
    relay.misc_dev.name = RELAY_NAME;
    relay.misc_dev.minor = RELAY_MINOR;
    relay.misc_dev.fops = &relay_fops;
    ret = misc_register(&relay.misc_dev);
    if(ret < 0){
        printk("Failed to register miscdev\r\n");
        ret = -EINVAL;
        goto fail_misc_register;
    }

    /* 二、初始化继电器 */
    //1.获取设备节点
    relay.nd = pdev->dev.of_node;
    if(IS_ERR(relay.nd)){
        printk("Failed to get node\r\n");
        ret = PTR_ERR(relay.nd);
        goto fail_dev_node;
    }

    //2.获取gpio
    relay.relay_gpio = of_get_named_gpio(relay.nd, "relay-gpios", 0);
    if(relay.relay_gpio < 0){
        printk("Failed to get gpio num\r\n");
        ret = -EINVAL;
        goto fail_get_gpio;
    }

    //3.申请gpio
    ret = gpio_request(relay.relay_gpio, "relay-gpio");
    if(ret < 0){
        printk("Failed to request gpio\r\n");
        ret = -EINVAL;
        goto fail_request_gpio;
    }

    //4. 设置gpio为输出
    ret = gpio_direction_output(relay.relay_gpio, 0);
    if(ret < 0){
        printk("Failed to set gpio direction\r\n");
        ret = -EINVAL;
        goto fail_set_gpio_direction;
    }

    dev_info(&pdev->dev, "=======relay initialized successfully=====\n");

    return 0;

fail_set_gpio_direction:
    gpio_free(relay.relay_gpio);
fail_request_gpio:
fail_get_gpio:
fail_dev_node:
    ret = misc_deregister(&relay.misc_dev);
    if(ret < 0){
        printk("Failed to deregister miscdev\r\n");
        ret = -EINVAL;
        return ret;
    }
fail_misc_register:
    return ret;
}

static int relay_remove(struct platform_device* pdev)
{
    int ret = -1;
    gpio_set_value(relay.relay_gpio, 0);

    /* 一、释放gpio*/
    gpio_free(relay.relay_gpio);

    /* 二、注销MISC设备 */
    ret = misc_deregister(&relay.misc_dev);
    if(ret < 0){
        printk("Failed to deregister miscdev\r\n");
        ret = -EINVAL;
        return ret;
    }

    dev_info(&pdev->dev, "=======relay removed=====\n");
    return 0;
}

static struct of_device_id beep_of_match_table[] = {
    {.compatible = "smarthome,relay"},
    {},
};

static struct platform_driver relay_driver = {
    .driver = {
        .name = "relay",                     /* 无设备树时，驱动与设备的匹配方式 */
        .of_match_table = beep_of_match_table,      /* 有设备树时，驱动与设备的匹配方式 */
    },
    .probe  = relay_probe,
    .remove = relay_remove
};

module_platform_driver(relay_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Chenghui Wei");

