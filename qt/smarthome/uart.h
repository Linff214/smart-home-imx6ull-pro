#ifndef UART_H
#define UART_H

#include <QThread>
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
#include <stdint.h>  //包含定宽整数类型的头文件

class UART : public QThread
{
    Q_OBJECT
public:
    explicit UART(QObject *parent = nullptr);
    ~UART();
    void run() override;
    void setCapture(bool flag);

signals:
    void readyReadHc05Data(char* buf);

private:
    QString uart3DevFile = "/dev/ttymxc2";      /* 串口3对应的设备节点文件 */
    uint32_t baudrate = 9600;       /* 波特率:9600bps */
    uint8_t dbit = 8;               /* 数据位:8bit */
    char parity = 'N';              /* 校验位:无校验 */
    uint8_t sbit = 1;               /* 停止位:1bit */

    static int fd;                   /* 文件描述符 */
    struct termios old_cfg;          /* 保存旧的配置参数 */

    int uart_init(void);
    void async_io_init(void);
    static UART* instance;
    static void io_handler(int sig, siginfo_t *info, void *context);
};


#endif // UART_H
