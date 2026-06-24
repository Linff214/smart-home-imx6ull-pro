#ifndef SG90_H
#define SG90_H

#include <QObject>
#include <QString>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>


class Sg90 : public QObject
{
    Q_OBJECT
public:
    explicit Sg90(QObject *parent = nullptr);

    int getSg90Angle(void);
    int setSg90Angle(int angle);

private:
    QString sg90DevFile = "/dev/sg90";    /* 舵机的设备节点文件 */
};

#endif // SG90_H
