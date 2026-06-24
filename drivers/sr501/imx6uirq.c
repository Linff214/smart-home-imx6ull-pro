/**
   *********************************************************************************************************
   * @file    imx6uirq.c 
   * @author  
   * @date    2025/03/07
   * @brief   Linux中断实验
   *            1.利用按键输入检测来学习linux中断的使用
   *            2.利用linxu内核定时器实现按键消抖
   *                定时器按键消抖原理：用户按下按键会触发按键中断，抖动也会触发按键中断
   *                              按键中断服务函数每次都会重启定时器，定时时间为10ms
   *                              只要按键还在抖动，那么定时器就会一直重启；只有最后一次抖动，定时器处理函数才会执行
   *                              在定时器处理函数中，判断按键状态，只要按键还是按下的状态，就说明按键是用户按下的
   *            3.异步通知：当设备可操作时，设备通过驱动程序向应用程序发送一个信号，应用程序收到信号后就可以访问设备
   *                如何在驱动程序中实现异步通知?
   *                (1)在设备结构体中定义一个 struct fasync_struct 类型的结构体指针变量
   *                (2)实现file_operations操作函数集合中的 fasync函数(在xxx_fasync函数中调用fasync_helper函数即可)
   *                (3)当关闭驱动文件时，释放之前定义的结构体指针变量(在xxx_release函数中调用xxx_fasync函数即可)
   *                注意：当设备可操作时，驱动程序要向应用程序发送信号 
   *                使用void kill_fasync(struct fasync_struct **fp, int sig, int band)函数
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
#include <linux/of.h>
#include <linux/of_address.h>
#include <linux/of_gpio.h>
#include <linux/semaphore.h>
#include <linux/timer.h>
#include <linux/of_irq.h>
#include <linux/irq.h>
#include <linux/fcntl.h>
#include <linux/wait.h>
#include <linux/poll.h>
#include <asm/mach/map.h>
#include <asm/uaccess.h>
#include <asm/io.h>

#define     IMX6UIRQ_DEV_COUNT          1                   /* 设备数量 */
#define     IMX6UIRQ_DEV_NAME           "imx6uirq"          /* 设备名称 */
#define     KEY_NUM                     1                   /* 按键数量 */

/* 键值 */
enum {
    KEY_INVAL = 0,
    KEY0_VAL,
};

/* 按键结构体：用于描述按键 */
struct key_dev{
    u8 value;                                   /* 键值 */
    int gpio_num;                               /* 按键所对应的gpio编号 */    
    int irq_num;                                /* 按键所对应的中断号 */    
    char name[10];                              /* 中断名称 */    
    int irq_flags;                              /* 中断标志，即中断触发方式 */
    irqreturn_t (*irq_handler)(int, void *);    /* 中断服务函数 */          
};

/* 设备结构体 */
struct imx6uirq_dev {
    dev_t devid;                        /* 设备号 */
    int major;                          /* 主设备号 */
    int minor;                          /* 次设备号 */
    struct cdev cdev;                   /* 字符设备 */
    struct class* cls;                  /* 类 */
    struct device* dev;                 /* 设备 */
    struct device_node* nd;             /* 设备节点 */
    struct key_dev key_array[KEY_NUM];  /* 按键数组 */
    struct timer_list timer;            /* 定义一个定时器 */
    atomic_t key_value;                 /* 键值 */
    atomic_t release_flag;              /* 有效按键标志位，有效按键：按下+松开 */
    u8 key_num;                         /* 当前按下的按键索引：0表示key0，1表示key1 */
    struct fasync_struct *async_queue;  /* 异步通知结构体 */
};

/* 具体设备 */
struct imx6uirq_dev imx6uirq;

static int imx6uirq_fasync(int fd, struct file* filp, int on)
{
    struct imx6uirq_dev* dev = (struct imx6uirq_dev*)filp->private_data;
    return fasync_helper(fd, filp, on, &dev->async_queue);
}

static int imx6uirq_open(struct inode *inode, struct file *filp)
{
    filp->private_data = &imx6uirq;             /* 将文件私有数据指向设备结构体 */
    return 0;
}

static int imx6uirq_release(struct inode *inode, struct file *filp)
{
    return imx6uirq_fasync(-1, filp, 0);
}


static ssize_t imx6uirq_read(struct file *filp, char __user *buf,
    size_t count, loff_t *ppos)
{
    u8 key_value = 0;
    u8 release_flag = 0;
    int ret = -1;
    struct imx6uirq_dev* dev = (struct imx6uirq_dev*)filp->private_data;

    key_value = atomic_read(&dev->key_value);
    release_flag = atomic_read(&dev->release_flag);
    /* 判断是否为有效按键(按下并释放) */
    if(key_value && release_flag){          //有效按键 
        ret = copy_to_user(buf, &key_value, sizeof(key_value));
        if(ret < 0){
            printk("copy_to_user failed\r\n");
            return ret;
        }
        /* 清除有效按键 */
        atomic_set(&dev->key_value, KEY_INVAL);          
        atomic_set(&dev->release_flag, 0);          
    }else{                                  //不是有效按键                   
        ret = -EINVAL; 
        return ret;
    }

    return 0;
}


/* 设备的操作函数集合 */
static const struct file_operations timer_ops = {
    .owner      = THIS_MODULE,
	.open		= imx6uirq_open,
	.release	= imx6uirq_release,
	.read		= imx6uirq_read,
    .fasync     = imx6uirq_fasync,
};

/* key0的中断服务函数 */
static irqreturn_t key0_handler(int irq, void* arg)
{
    struct imx6uirq_dev* dev = (struct imx6uirq_dev*)arg;
    dev->key_num = 0;
    mod_timer(&dev->timer, dev->timer.expires);                 /* 重启定时器 */

    return IRQ_RETVAL(IRQ_HANDLED);
}

/* 定时器处理函数 */
static void timer_func(unsigned long arg)
{
    u8 value = 0;
    struct key_dev key;
    struct imx6uirq_dev* dev = (struct imx6uirq_dev*)arg;
    
    //判断按键是否按下
    key = dev->key_array[dev->key_num];             
    value = gpio_get_value(key.gpio_num);
    if(0 == value){                         /* 按键真的按下 */
        atomic_set(&dev->key_value, key.value);
    }else{                                  /* 按键松开 */
        atomic_set(&dev->release_flag, 1);
    }

    /* 设备可操作时，发送信号给应用程序 */
    if(atomic_read(&dev->key_value) && atomic_read(&dev->release_flag)){        
        kill_fasync(&dev->async_queue, SIGIO, POLLIN);
    }
}

/* 按键初始化 */
static int mykey_init(struct imx6uirq_dev* dev){
    int ret = -1;
    int i = 0;

    /* 一、按键IO初始化 */
    //1.获取设备节点
    dev->nd = of_find_node_by_path("/key");
    if(IS_ERR(dev->nd)){
        printk("Failed to find node\r\n");
        ret = PTR_ERR(dev->nd);
        goto fail_find_node;
    }

    //2.获取gpio编号
    for(i = 0; i < KEY_NUM; i++){
        dev->key_array[i].gpio_num =  of_get_named_gpio(dev->nd, "key-gpios", i);
        if(dev->key_array[i].gpio_num < 0){
            printk("Failed to get gpio number for key %d\r\n", i);
            ret = -EINVAL;
            goto fail_get_gpio;
        }
    }

    //3.申请gpio
    for(i = 0; i < KEY_NUM; i++){
        memset(dev->key_array[i].name, i, sizeof(dev->key_array[i].name));
        sprintf(dev->key_array[i].name, "key_array%d", i);
        ret = gpio_request(dev->key_array[i].gpio_num, dev->key_array[i].name);
        if(ret < 0){
            printk("Failed to request gpio for key %d\r\n", i);
            ret = -EBUSY;
            goto fail_request_gpio;
        }
    }

    //4.设置gpio为输入
    for(i = 0; i < KEY_NUM; i++){
        ret = gpio_direction_input(dev->key_array[i].gpio_num);
        if(ret < 0){
            printk("Failed to set direction for key %d\r\n", i);
            ret = -EIO;
            goto fail_set_direction;
        }
    }

    /* 二、按键中断初始化 */
    //1.获取中断号
    for(i = 0; i < KEY_NUM; i++){
        // dev->key_array[i].irq_num = irq_of_parse_and_map(dev->nd, i);
        dev->key_array[i].irq_num = gpio_to_irq(dev->key_array[i].gpio_num);
    }

    //2.注册中断服务函数
    dev->key_array[0].irq_flags = IRQ_TYPE_EDGE_BOTH;
    dev->key_array[0].irq_handler = key0_handler;
    dev->key_array[0].value = KEY0_VAL;

    for(i = 0; i < KEY_NUM; i++){
        ret = request_irq(dev->key_array[i].irq_num, dev->key_array[i].irq_handler, dev->key_array[i].irq_flags, dev->key_array[i].name, dev);
        if(ret < 0){
            printk("Failed to request irq for key %d\r\n", i);
            ret = -EINVAL;
            goto fail_request_irq;
        }
    }

    return 0;

fail_request_irq:
fail_set_direction:
    for(i = 0; i < KEY_NUM; i++){
        gpio_free(dev->key_array[i].gpio_num);
    }
fail_request_gpio:
fail_get_gpio:
fail_find_node:
    return 0;
}

/* 驱动入口函数 */
static int __init imx6uirq_init(void)
{
    int ret = -1;

    /* 一、注册字符设备 */
    //1.申请设备号
    imx6uirq.major = 0;
    if(imx6uirq.major){             /* 给定了主设备号 */
        imx6uirq.devid = MKDEV(imx6uirq.major, 0);
        ret = register_chrdev_region(imx6uirq.devid, IMX6UIRQ_DEV_COUNT, IMX6UIRQ_DEV_NAME);

    }else{                      /* 未给定主设备号 */
        ret = alloc_chrdev_region(&imx6uirq.devid, 0, IMX6UIRQ_DEV_COUNT, IMX6UIRQ_DEV_NAME);
        imx6uirq.major = MAJOR(imx6uirq.devid);
        imx6uirq.minor = MINOR(imx6uirq.devid);
    }
    if(ret < 0){
        printk("Failed to allow devid\r\n");
        ret = -EINVAL;
        goto fail_devid;
    }
    printk("imx6uirq major = %d, minor = %d\r\n", imx6uirq.major, imx6uirq.minor);

    //2.添加字符设备
    imx6uirq.cdev.owner = timer_ops.owner;
    cdev_init(&imx6uirq.cdev, &timer_ops);
    ret = cdev_add(&imx6uirq.cdev, imx6uirq.devid, IMX6UIRQ_DEV_COUNT);
    if(ret < 0){
        printk("Failed to add cdev\r\n");
        ret = -EINVAL;
        goto fail_cdev;
    }

    /* 二、自动创建设备节点文件 */
    //1.创建类
    imx6uirq.cls = class_create(imx6uirq.cdev.owner, IMX6UIRQ_DEV_NAME);
    if(IS_ERR(imx6uirq.cls)){
        printk("Failed to create class\r\n");
        ret = PTR_ERR(imx6uirq.cls);
        goto fail_cls;
    }

    //2.创建设备
    imx6uirq.dev = device_create(imx6uirq.cls, NULL, imx6uirq.devid, NULL, IMX6UIRQ_DEV_NAME);
    if(IS_ERR(imx6uirq.dev)){
        printk("Failed to create device\r\n");
        ret = PTR_ERR(imx6uirq.dev);
        goto fail_dev;
    }

    /* 三、设备初始化 */
    //1.按键初始化
    ret = mykey_init(&imx6uirq);
    if(ret < 0){
        printk("Failed to init key\r\n");
        goto fail_key;
    }

    //2.定时器初始化
    init_timer(&imx6uirq.timer);
    imx6uirq.timer.function = timer_func;
    imx6uirq.timer.data = (unsigned long)&imx6uirq;
    imx6uirq.timer.expires = jiffies + msecs_to_jiffies(10);         /* 定时时间10ms */

    atomic_set(&imx6uirq.key_value, KEY_INVAL);
    atomic_set(&imx6uirq.release_flag, 0);

    return 0;

fail_key:
    device_destroy(imx6uirq.cls, imx6uirq.devid);
fail_dev:
    class_destroy(imx6uirq.cls);
fail_cls:
    cdev_del(&imx6uirq.cdev);
fail_cdev:
    unregister_chrdev_region(imx6uirq.devid, IMX6UIRQ_DEV_COUNT);
fail_devid:
    return ret;
}

/* 驱动出口函数 */
static void __exit imx6uirq_exit(void)
{
    int i = 0;
    /* 删除内核定时器 */
    del_timer_sync(&imx6uirq.timer);

    /* 一、释放中断和GPIO */
    for (i = 0; i < KEY_NUM; i++)
    {
        free_irq(imx6uirq.key_array[i].irq_num, &imx6uirq);
        gpio_free(imx6uirq.key_array[i].gpio_num);
    }

    /* 二、删除设备节点文件 */
    //1.摧毁设备
    device_destroy(imx6uirq.cls, imx6uirq.devid);

    //2.摧毁类
    class_destroy(imx6uirq.cls);

    /* 三、注销字符设备 */
    //1.删除字符设备
    cdev_del(&imx6uirq.cdev);

    //2.释放设备号
    unregister_chrdev_region(imx6uirq.devid, IMX6UIRQ_DEV_COUNT);
}


/* 注册驱动入口与出口函数 */
module_init(imx6uirq_init);
module_exit(imx6uirq_exit);
MODULE_LICENSE("GPL");
MODULE_AUTHOR("Chenghui Wei");