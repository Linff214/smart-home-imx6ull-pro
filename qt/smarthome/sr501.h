#ifndef SR501_H
#define SR501_H

#include <QObject>
#include <QString>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>

class Sr501 : public QObject
{
    Q_OBJECT
public:
    explicit Sr501(QObject *parent = nullptr);
    ~Sr501();

signals:
    void readyReadSr501Data(int value);     /* Qt的信号不能是静态函数！！！ */

private:
    QString sr501DevFile = "/dev/sr501";    /* sr501的设备节点文件 */
    static int fd;
    static u_int8_t value;
    static Sr501* instance;                 /* 指向this指针，通过instance来发送信号 */
    void emitSignal(void);
    static void sigHandler(int sigNum);

};

#endif // SR501_H
