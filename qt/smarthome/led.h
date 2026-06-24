#ifndef LED_H
#define LED_H

#include <QObject>
#include <QString>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>
#include <QDebug>
class Led : public QObject
{
    Q_OBJECT
public:
    explicit Led(QObject *parent = nullptr);

    bool getLedState(void);
    int setLedState(int value);

private:
    QString ledDevFile = "/dev/led";    /* led的设备节点文件 */
};

#endif // LED_H
