/*
 * 28BYJ-48 stepper motor driver for the smart_home project.
 *
 * Device tree:
 *   compatible = "smarthome,stepper";
 *   stepper-gpios = <...>, <...>, <...>, <...>;
 *
 * User API:
 *   /dev/stepper
 *   write int angle: 0..180
 *   read  int angle: current remembered angle
 */
#include <linux/types.h>
#include <linux/kernel.h>
#include <linux/delay.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/errno.h>
#include <linux/gpio.h>
#include <linux/of_gpio.h>
#include <linux/platform_device.h>
#include <linux/miscdevice.h>
#include <linux/fs.h>
#include <linux/mutex.h>
#include <asm/uaccess.h>

#define STEPPER_NAME            "stepper"
#define STEPPER_GPIO_COUNT      4
#define STEPPER_MAX_ANGLE       180
#define STEPPER_STEPS_PER_REV   4096
#define STEPPER_STEP_DELAY_US   2000

struct stepper_dev {
    int gpios[STEPPER_GPIO_COUNT];
    int current_step;
    int current_angle;
    int phase;
    struct mutex lock;
    struct miscdevice misc_dev;
};

static struct stepper_dev stepper;

static const u8 half_step_table[8][STEPPER_GPIO_COUNT] = {
    {1, 0, 0, 0},
    {1, 1, 0, 0},
    {0, 1, 0, 0},
    {0, 1, 1, 0},
    {0, 0, 1, 0},
    {0, 0, 1, 1},
    {0, 0, 0, 1},
    {1, 0, 0, 1},
};

static void stepper_set_phase(struct stepper_dev *dev)
{
    int i;

    for (i = 0; i < STEPPER_GPIO_COUNT; i++)
        gpio_set_value(dev->gpios[i], half_step_table[dev->phase][i]);
}

static void stepper_disable_outputs(struct stepper_dev *dev)
{
    int i;

    for (i = 0; i < STEPPER_GPIO_COUNT; i++)
        gpio_set_value(dev->gpios[i], 0);
}

static void stepper_move_one_step(struct stepper_dev *dev, int dir)
{
    dev->phase += dir;
    if (dev->phase < 0)
        dev->phase = 7;
    else if (dev->phase > 7)
        dev->phase = 0;

    stepper_set_phase(dev);
    usleep_range(STEPPER_STEP_DELAY_US, STEPPER_STEP_DELAY_US + 500);
}

static void stepper_move_to_angle(struct stepper_dev *dev, int angle)
{
    int target_step;
    int delta;
    int dir;

    if (angle < 0)
        angle = 0;
    else if (angle > STEPPER_MAX_ANGLE)
        angle = STEPPER_MAX_ANGLE;

    target_step = angle * STEPPER_STEPS_PER_REV / 360;
    delta = target_step - dev->current_step;
    dir = delta >= 0 ? 1 : -1;

    while (delta) {
        stepper_move_one_step(dev, dir);
        dev->current_step += dir;
        delta -= dir;
    }

    dev->current_angle = dev->current_step * 360 / STEPPER_STEPS_PER_REV;
    stepper_disable_outputs(dev);
}

static int stepper_open(struct inode *inode, struct file *filp)
{
    filp->private_data = &stepper;
    return 0;
}

static ssize_t stepper_write(struct file *filp, const char __user *buf,
                             size_t size, loff_t *ppos)
{
    int ret;
    int angle;
    struct stepper_dev *dev = filp->private_data;

    if (size != sizeof(angle))
        return -EINVAL;

    ret = copy_from_user(&angle, buf, sizeof(angle));
    if (ret)
        return -EFAULT;

    mutex_lock(&dev->lock);
    stepper_move_to_angle(dev, angle);
    mutex_unlock(&dev->lock);

    return sizeof(angle);
}

static ssize_t stepper_read(struct file *filp, char __user *buf,
                            size_t size, loff_t *ppos)
{
    int ret;
    int angle;
    struct stepper_dev *dev = filp->private_data;

    if (size < sizeof(angle))
        return -EINVAL;

    mutex_lock(&dev->lock);
    angle = dev->current_angle;
    mutex_unlock(&dev->lock);

    ret = copy_to_user(buf, &angle, sizeof(angle));
    if (ret)
        return -EFAULT;

    return sizeof(angle);
}

static const struct file_operations stepper_fops = {
    .owner = THIS_MODULE,
    .open = stepper_open,
    .read = stepper_read,
    .write = stepper_write,
};

static int stepper_probe(struct platform_device *pdev)
{
    int i;
    int ret;
    char name[16];

    mutex_init(&stepper.lock);
    stepper.current_step = 0;
    stepper.current_angle = 0;
    stepper.phase = 0;

    for (i = 0; i < STEPPER_GPIO_COUNT; i++) {
        stepper.gpios[i] = of_get_named_gpio(pdev->dev.of_node,
                                             "stepper-gpios", i);
        if (stepper.gpios[i] < 0) {
            dev_err(&pdev->dev, "failed to get stepper gpio %d\n", i);
            return -EINVAL;
        }

        snprintf(name, sizeof(name), "stepper%d", i);
        ret = gpio_request(stepper.gpios[i], name);
        if (ret) {
            dev_err(&pdev->dev, "failed to request gpio %d\n", i);
            goto fail_gpio;
        }

        ret = gpio_direction_output(stepper.gpios[i], 0);
        if (ret) {
            dev_err(&pdev->dev, "failed to set gpio %d output\n", i);
            gpio_free(stepper.gpios[i]);
            goto fail_gpio;
        }
    }

    stepper.misc_dev.minor = MISC_DYNAMIC_MINOR;
    stepper.misc_dev.name = STEPPER_NAME;
    stepper.misc_dev.fops = &stepper_fops;

    ret = misc_register(&stepper.misc_dev);
    if (ret) {
        dev_err(&pdev->dev, "failed to register misc device\n");
        goto fail_gpio;
    }

    platform_set_drvdata(pdev, &stepper);
    dev_info(&pdev->dev, "stepper initialized successfully\n");
    return 0;

fail_gpio:
    while (--i >= 0) {
        gpio_set_value(stepper.gpios[i], 0);
        gpio_free(stepper.gpios[i]);
    }
    return ret;
}

static int stepper_remove(struct platform_device *pdev)
{
    int i;
    struct stepper_dev *dev = platform_get_drvdata(pdev);

    misc_deregister(&dev->misc_dev);
    stepper_disable_outputs(dev);

    for (i = 0; i < STEPPER_GPIO_COUNT; i++)
        gpio_free(dev->gpios[i]);

    dev_info(&pdev->dev, "stepper removed\n");
    return 0;
}

static const struct of_device_id stepper_of_match_table[] = {
    { .compatible = "smarthome,stepper" },
    { }
};
MODULE_DEVICE_TABLE(of, stepper_of_match_table);

static struct platform_driver stepper_driver = {
    .driver = {
        .name = STEPPER_NAME,
        .of_match_table = stepper_of_match_table,
    },
    .probe = stepper_probe,
    .remove = stepper_remove,
};

module_platform_driver(stepper_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Codex");
MODULE_DESCRIPTION("Smart home 28BYJ-48 stepper driver");
