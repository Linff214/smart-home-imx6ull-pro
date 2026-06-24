#ifndef BEEP_H
#define BEEP_H

#include <QObject>
#include <QString>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>

class Beep : public QObject
{
    Q_OBJECT
public:
    explicit Beep(QObject *parent = nullptr);

    bool getBeepState(void);
    int setBeepState(int value);

private:
    QString beepDevFile = "/dev/miscbeep";    /* beep的设备节点文件 */
};

#endif // BEEP_H
