#ifndef RELAY_H
#define RELAY_H

#include <QObject>
#include <QString>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>

class Relay : public QObject
{
    Q_OBJECT
public:
    explicit Relay(QObject *parent = nullptr);

    bool getRelayState(void);
    int setRelayState(int value);

private:
    QString relayDevFile = "/dev/relay";    /* beep的设备节点文件 */

};

#endif // RELAY_H
