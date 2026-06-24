/**
   *********************************************************************************************************
   * @file    dht11.c 
   * @author  
   * @date    2025/04/12
   * @brief   温湿度传感器(DHT11)驱动程序
   *            platform驱动框架 + misc驱动框架(字符设备驱动框架)      单总线
   *            
   *            一、DHT11
   *                工作电压：5V
   * 
   *            二、硬件连接
   *                DHT11           SOC
   *                VCC             VCC
   *                GND             GND
   *                DATA            SNVS_TAMPER4(GPIO5_IO04) 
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

#define     DHT11_MINOR             MISC_DYNAMIC_MINOR
#define     DHT11_NAME              "dht11"

/* 继电器设备结构体 */
struct dht11_dev{
    int dht11_gpio;                     /* gpio编号 */
    struct device_node* nd;             /* 设备节点 */
    struct miscdevice misc_dev;         /* misc设备 */
};

/* 继电器 */
struct dht11_dev dht11;


static int dht11_set_io_out(struct dht11_dev* dev, u8 value)
{
    return gpio_direction_output(dev->dht11_gpio, value);
}

static int dht11_set_io_in(struct dht11_dev* dev)
{
    return gpio_direction_input(dev->dht11_gpio);
}

static int dht11_get_io(struct dht11_dev* dev)
{
    return gpio_get_value(dev->dht11_gpio);
}

static int dht11_init(struct dht11_dev* dev)
{
    int ret = -1;

    //1.获取设备节点
    dev->nd = of_find_node_by_path("/dht11");
    if(IS_ERR(dev->nd)){
        printk("Failed to get node\r\n");
        ret = PTR_ERR(dev->nd);
        goto fail_dev_node;
    }

    //2.获取gpio
    dev->dht11_gpio = of_get_named_gpio(dev->nd, "dht11-gpios", 0);
    if(dev->dht11_gpio < 0){
        printk("Failed to get gpio num\r\n");
        ret = -EINVAL;
        goto fail_get_gpio;
    }

    //3.申请gpio
    ret = gpio_request(dev->dht11_gpio, "dht11-gpio");
    if(ret < 0){
        printk("Failed to request gpio\r\n");
        ret = -EINVAL;
        goto fail_request_gpio;
    }

    //4. 设置gpio为输出
    ret = gpio_direction_output(dev->dht11_gpio, 1);
    if(ret < 0){
        printk("Failed to set gpio direction\r\n");
        ret = -EINVAL;
        goto fail_set_gpio_direction;
    }
    
    return 0;

fail_set_gpio_direction:
    gpio_free(dht11.dht11_gpio);
fail_request_gpio:
fail_get_gpio:
fail_dev_node:
    return ret;
}

/* 主机发送开启信号，并判断dht11是否应答 */
static int dht11_is_ack(struct dht11_dev* dev)
{
    int time = 0;
 
    dht11_set_io_out(dev, 1);
    udelay(5);

    dht11_set_io_out(dev, 0);
    mdelay(20);

    dht11_set_io_out(dev, 1);
    udelay(30);

    dht11_set_io_in(dev);

    /* 等待低电平：正常情况下，dht11会拉低数据线，保持约83us，作为响应信号 */
    time = 0;
    while(dht11_get_io(dev) != 0) {
        udelay(1);
        time++;
        if (time > 100)
        return -1;
    }

    /* 过滤低电平 */
    time = 0;
    while(dht11_get_io(dev) == 0) {
        udelay(1);
        time++;
        if (time > 100)
        return -2;
    }

    /* 过滤高电平 */
    time = 0;
    while(dht11_get_io(dev) == 1) {
        udelay(1);
        time++;
        if (time > 100)
        return -3;
    }

    return 0;
}

/* 获取dht11发送的一个字节数据 */
static u8 dht11_read_byte(struct dht11_dev* dev)
{
    u8 i, time = 0, data = 0;
 
    for(i = 0; i < 8; i++) {
        /* 过滤低电平 */
        time = 0;
        while(dht11_get_io(dev) == 0) {
            udelay(1);
            time++;
            if (time > 100) {
                return -EINVAL;
            }
        }
        
        /* 直接延时45us，然后再读取数据线，就可以判断是1还是0 */
        udelay(45);
        if (dht11_get_io(dev) == 1) {
            data |= 1 << (7 - i);

            /* 过滤高电平 */
            time = 0;
            while(dht11_get_io(dev) == 1) {
                udelay(1);
                time++;
                if (time > 100)
                    return -EINVAL;
            }
        }
    }
    
    return data;
}

static int dht11_open(struct inode *inode, struct file *filp)
{
    filp->private_data = &dht11;             /* 将文件私有数据指向设备结构体 */
    return 0;
}

static int dht11_release(struct inode *inode, struct file *filp)
{
    return 0;
}

static ssize_t dht11_read(struct file *filp, char __user *buf,
    size_t count, loff_t *ppos)
{
    int ret = 0;
    u8 data[5] = {0};
    struct dht11_dev* dev = (struct dht11_dev*)filp->private_data;

    ret = dht11_is_ack(dev);
    if (ret == 0){
        data[0] = dht11_read_byte(dev);
        data[1] = dht11_read_byte(dev);
        data[2] = dht11_read_byte(dev);
        data[3] = dht11_read_byte(dev);
        data[4] = dht11_read_byte(dev);

        ret = copy_to_user(buf, &data, sizeof(data)); 
    }else
        printk("error.number:%d,\r\n",ret);

    return ret;
}

/* 字符设备操作函数集合 */
static struct file_operations dht11_fops = {
    .owner      = THIS_MODULE,
	.open		= dht11_open,
	.release	= dht11_release,
    .read       = dht11_read,
};


static int dht11_probe(struct platform_device* pdev)
{
    int ret = -1;
    /* 一、注册MISC设备 */
    dht11.misc_dev.name = DHT11_NAME;
    dht11.misc_dev.minor = DHT11_MINOR;
    dht11.misc_dev.fops = &dht11_fops;
    ret = misc_register(&dht11.misc_dev);
    if(ret < 0){
        printk("Failed to register miscdev\r\n");
        ret = -EINVAL;
        goto fail_misc_register;
    }

    /* 二、初始化DHT11 */
    ret = dht11_init(&dht11);
    if(ret < 0){
        printk("Failed to register miscdev\r\n");
        ret = -EINVAL;
        goto fail_dht11;
    }
    
    dev_info(&pdev->dev, "=======dht11 initialized successfully=====\n");

    return 0;

fail_dht11:
    misc_deregister(&dht11.misc_dev);

fail_misc_register:
    return ret;
}

static int dht11_remove(struct platform_device* pdev)
{
    int ret = -1;
    gpio_set_value(dht11.dht11_gpio, 0);

    /* 一、释放gpio*/
    gpio_free(dht11.dht11_gpio);

    /* 二、注销MISC设备 */
    misc_deregister(&dht11.misc_dev);
    

    dev_info(&pdev->dev, "=======dht11 removed=====\n");
    return 0;
}

static struct of_device_id dht11_of_match_table[] = {
    {.compatible = "smarthome,dht11"},
    {},
};

static struct platform_driver dht11_driver = {
    .driver = {
        .name = "dht11",                            /* 无设备树时，驱动与设备的匹配方式 */
        .of_match_table = dht11_of_match_table,      /* 有设备树时，驱动与设备的匹配方式 */
    },
    .probe  = dht11_probe,
    .remove = dht11_remove
};

module_platform_driver(dht11_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Chenghui Wei");

