/**
   *********************************************************************************************************
   * @file    hc05APP.c 
   * @author  
   * @date    2025/03/21
   * @brief   测试APP，用于测试编写好的驱动文件
   *            hc-05蓝牙模块采用UART与SOC进行通信，所以hc-05的驱动程序其实就是UART外设的驱动程序，NXP已经写好了。
   *            所以，我们只需要学习如何进行串口应用编程，从而使用UART来实现SOC与Sensor的通信。
   * 
   *            HC-05蓝牙模块命令响应模式和自动连接模式
   *            (1)在命令响应模式下，模块可接收并执行AT指令，进而配置蓝牙模块(蓝牙名称、密码....)
   *            (2)在自动连接模式下，可以进行数据传输
   * 
   *            如何进入AT模式?
   *                1.模块上电，未配对情况下就是AT模式，波特率为默认为9600，发送AT指令时需要置高一次PIO11。
   *                2.PIO11置高电平后，模块上电，此时模块进入AT模式，波特率固定为：38400，可以直接发送AT指令。
   *             PIO11置高什么意思?  模块上有个小按键，按下就是PIO11置高
   *        
   *            如何区分AT模式和自动连接模式?
   *                在蓝牙模块上有灯，当灯快闪的时候，就是自动连接工作模式；
   *                                当灯慢闪的时候，就是命令响应工作模式。
   * 
   *            本代码参考正点原子《I.MX6U 嵌入式 Linux C应用编程指南 V1.5》26.2小节
   *            
   *********************************************************************************************************
**/
#define _GNU_SOURCE     //在源文件开头定义_GNU_SOURCE宏
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <string.h>
#include <signal.h>
#include <termios.h>

typedef struct uart_hardware_cfg {
    unsigned int baudrate;      /* 波特率 */
    unsigned char dbit;         /* 数据位 */
    char parity;                /* 奇偶校验 */
    unsigned char sbit;         /* 停止位 */
} uart_cfg_t;

static struct termios old_cfg;  //用于保存终端的配置参数
static int fd;                  //串口终端对应的文件描述符

/**
 ** 串口初始化操作
 ** 参数device表示串口终端的设备节点
 **/
static int uart_init(const char *device)
{
    /* 打开串口终端 */
    fd = open(device, O_RDWR | O_NOCTTY);
    if (0 > fd) {
        fprintf(stderr, "open error: %s: %s\n", device, strerror(errno));
        return -1;
    }

    /* 获取串口当前的配置参数 */
    if (0 > tcgetattr(fd, &old_cfg)) {
        fprintf(stderr, "tcgetattr error: %s\n", strerror(errno));
        close(fd);
        return -1;
    }

    return 0;
}

/**
 ** 串口配置
 ** 参数cfg指向一个uart_cfg_t结构体对象
 **/
static int uart_cfg(const uart_cfg_t *cfg)
{
    struct termios new_cfg = {0};   //将new_cfg对象清零
    speed_t speed;

    /* 设置为原始模式 */
    cfmakeraw(&new_cfg);

    /* 使能接收 */
    new_cfg.c_cflag |= CREAD;

    /* 设置波特率 */
    switch (cfg->baudrate) {
    case 1200: speed = B1200;
        break;
    case 1800: speed = B1800;
        break;
    case 2400: speed = B2400;
        break;
    case 4800: speed = B4800;
        break;
    case 9600: speed = B9600;
        break;
    case 19200: speed = B19200;
        break;
    case 38400: speed = B38400;
        break;
    case 57600: speed = B57600;
        break;
    case 115200: speed = B115200;
        break;
    case 230400: speed = B230400;
        break;
    case 460800: speed = B460800;
        break;
    case 500000: speed = B500000;
        break;
    default:    //默认配置为115200
        speed = B115200;
        printf("default baud rate: 115200\n");
        break;
    }

    if (0 > cfsetspeed(&new_cfg, speed)) {
        fprintf(stderr, "cfsetspeed error: %s\n", strerror(errno));
        return -1;
    }

    /* 设置数据位大小 */
    new_cfg.c_cflag &= ~CSIZE;  //将数据位相关的比特位清零
    switch (cfg->dbit) {
    case 5:
        new_cfg.c_cflag |= CS5;
        break;
    case 6:
        new_cfg.c_cflag |= CS6;
        break;
    case 7:
        new_cfg.c_cflag |= CS7;
        break;
    case 8:
        new_cfg.c_cflag |= CS8;
        break;
    default:    //默认数据位大小为8
        new_cfg.c_cflag |= CS8;
        printf("default data bit size: 8\n");
        break;
    }

    /* 设置奇偶校验 */
    switch (cfg->parity) {
    case 'N':       //无校验
        new_cfg.c_cflag &= ~PARENB;
        new_cfg.c_iflag &= ~INPCK;
        break;
    case 'O':       //奇校验
        new_cfg.c_cflag |= (PARODD | PARENB);
        new_cfg.c_iflag |= INPCK;
        break;
    case 'E':       //偶校验
        new_cfg.c_cflag |= PARENB;
        new_cfg.c_cflag &= ~PARODD; /* 清除PARODD标志，配置为偶校验 */
        new_cfg.c_iflag |= INPCK;
        break;
    default:    //默认配置为无校验
        new_cfg.c_cflag &= ~PARENB;
        new_cfg.c_iflag &= ~INPCK;
        printf("default parity: N\n");
        break;
    }

    /* 设置停止位 */
    switch (cfg->sbit) {
    case 1:     //1个停止位
        new_cfg.c_cflag &= ~CSTOPB;
        break;
    case 2:     //2个停止位
        new_cfg.c_cflag |= CSTOPB;
        break;
    default:    //默认配置为1个停止位
        new_cfg.c_cflag &= ~CSTOPB;
        printf("default stop bit size: 1\n");
        break;
    }

    /* 将MIN和TIME设置为0 */
    new_cfg.c_cc[VTIME] = 0;
    new_cfg.c_cc[VMIN] = 0;

    /* 清空缓冲区 */
    if (0 > tcflush(fd, TCIOFLUSH)) {
        fprintf(stderr, "tcflush error: %s\n", strerror(errno));
        return -1;
    }

    /* 写入配置、使配置生效 */
    if (0 > tcsetattr(fd, TCSANOW, &new_cfg)) {
        fprintf(stderr, "tcsetattr error: %s\n", strerror(errno));
        return -1;
    }

    /* 配置OK 退出 */
    return 0;
}



/**
 ** 信号处理函数，当串口有数据可读时，会跳转到该函数执行
 **/
static void io_handler(int sig, siginfo_t *info, void *context)
{
    int ret;
    unsigned char value;
    unsigned char buf[16] = {0};

    if(SIGRTMIN != sig)
        return;

    /* 判断串口是否有数据可读 */
    if (POLL_IN == info->si_code) {
        ret = read(fd, buf, sizeof(buf));     //一次最多读16个字节数据
        if(ret < 0){
            return ;
        }

        printf("%s\n", buf);

        /* 解析数据 */
        if (!strncmp("door=", buf, 5)){
            printf("door\n");
            value = atoi(&buf[5]);
            printf("value = %d\n", value);
            /* 控制继电器 */

        }
        else if (!strncmp("beep=", buf, 5)){
            printf("beep\n");
            value = atoi(&buf[5]);
            printf("value = %d\n", value);
            /* 控制蜂鸣器 */
        
        }
        else if (!strncmp("led=", buf, 4)){
            printf("led\n");
            value = atoi(&buf[4]);
            printf("value = %d\n", value);
            /* 控制LED */

        }
        else if (!strncmp("curtain=", buf, 8)){
            printf("curtain\n");
            value = atoi(&buf[8]);
            printf("value = %d\n", value);
            /* 控制舵机 */

        }

    }
}

/**
 ** 异步I/O初始化函数
 **/
static void async_io_init(void)
{
    struct sigaction sigatn;
    int flag;

    /* 使能异步I/O */
    flag = fcntl(fd, F_GETFL);  //使能串口的异步I/O功能
    flag |= O_ASYNC;
    fcntl(fd, F_SETFL, flag);

    /* 设置异步I/O的所有者 */
    fcntl(fd, F_SETOWN, getpid());

    /* 指定实时信号SIGRTMIN作为异步I/O通知信号 */
    fcntl(fd, F_SETSIG, SIGRTMIN);

    /* 为实时信号SIGRTMIN注册信号处理函数 */
    sigatn.sa_sigaction = io_handler;   //当串口有数据可读时，会跳转到io_handler函数
    sigatn.sa_flags = SA_SIGINFO;
    sigemptyset(&sigatn.sa_mask);
    sigaction(SIGRTMIN, &sigatn, NULL);
}

/**
 *  测试命令：
 *       ./hc05APP /dev/ttymxc2 
 * 
 */
int main(int argc, char *argv[])
{
    const char* device_file = argv[1];          /* 串口设备文件名称 */
    uart_cfg_t cfg = {                          /* 串口配置结构体 */
        .baudrate = 9600,  //波特率：9600bps
        .dbit = 8,          //数据位：8bit
        .parity = 'N',      //校验位：无校验
        .sbit = 1,          //停止位：1bit
    };

    if(argc != 2){
        printf("Error Usage!\n");
        exit(EXIT_FAILURE);
    }

    /* 串口初始化 */
    if (uart_init(device_file))
        exit(EXIT_FAILURE);

    /* 串口配置 */
    if (uart_cfg(&cfg)) {
        tcsetattr(fd, TCSANOW, &old_cfg);   //恢复到之前的配置
        close(fd);
        exit(EXIT_FAILURE);
    }

    /* 读|写串口 */
    async_io_init();	            //使用异步I/O方式读取串口的数据，调用该函数去初始化串口的异步I/O

#if 0
    write(fd, "AT\r\n", strlen("AT\r\n") + 1); //向蓝牙发送数据，测试蓝牙是否正常
    usleep(100000);
    write(fd, "AT+VERSION?\r\n", strlen("AT+VERSION?\r\n") + 1); 	
    usleep(100000);    
    write(fd, "AT+PSWD?\r\n", strlen("AT+PSWD?\r\n") + 1); 	  
    usleep(100000);  
    write(fd, "AT+UART?\r\n", strlen("AT+UART?\r\n") + 1); 	            //获取蓝牙串口参数
    usleep(100000);
#endif

    while(1){
        sleep(1);
    }

    /* 退出 */
    tcsetattr(fd, TCSANOW, &old_cfg);   //恢复到之前的配置
    close(fd);
    exit(EXIT_SUCCESS);
}
