#ifndef LIGHTSENSOR_H
#define LIGHTSENSOR_H

#include <QObject>
#include <QString>
#include <QTimer>

class LightSensor : public QObject
{
    Q_OBJECT
public:
    explicit LightSensor(QObject *parent = nullptr);
    ~LightSensor();

    void setCapture(bool flag);
    QString lightData(void) const;

signals:
    void readyReadLightData(void);

private slots:
    void timerHandler(void);

private:
    QTimer* timer;
    QString light;
    int adcChannel = 3;

    QString readData(void);
    QString findIioFile(const QString &name) const;
    bool readTextFile(const QString &path, QString *value) const;
};

#endif // LIGHTSENSOR_H
