#ifndef STEPPER_H
#define STEPPER_H

#include <QObject>
#include <QString>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>

class Stepper : public QObject
{
    Q_OBJECT
public:
    explicit Stepper(QObject *parent = nullptr);

    int getAngle(void);
    int setAngle(int angle);

private:
    QString stepperDevFile = "/dev/stepper";
};

#endif // STEPPER_H
