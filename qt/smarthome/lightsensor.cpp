#include "lightsensor.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>

LightSensor::LightSensor(QObject *parent) : QObject(parent)
{
    this->timer = new QTimer(this);
    this->timer->setInterval(1000);
    connect(this->timer, &QTimer::timeout, this, &LightSensor::timerHandler);
}

LightSensor::~LightSensor()
{
    delete this->timer;
}

void LightSensor::setCapture(bool flag)
{
    if(flag)
        this->timer->start();
    else
        this->timer->stop();
}

QString LightSensor::lightData() const
{
    return this->light;
}

void LightSensor::timerHandler()
{
    this->light = this->readData();
    emit readyReadLightData();
}

QString LightSensor::readData()
{
    QString raw;
    QString scale;
    QString rawPath = findIioFile(QString("in_voltage%1_raw").arg(this->adcChannel));
    QString scalePath;

    if(rawPath.isEmpty() || !readTextFile(rawPath, &raw))
        return "open adc error";

    scalePath = QFileInfo(rawPath).absolutePath() + "/in_voltage_scale";
    raw = raw.trimmed();

    if(!scalePath.isEmpty() && readTextFile(scalePath, &scale)) {
        bool rawOk = false;
        bool scaleOk = false;
        double rawValue = raw.toDouble(&rawOk);
        double scaleValue = scale.trimmed().toDouble(&scaleOk);

        if(rawOk && scaleOk) {
            double voltage = rawValue * scaleValue / 1000.0;
            return QString("%1 (%2V)").arg(raw).arg(voltage, 0, 'f', 3);
        }
    }

    return raw;
}

QString LightSensor::findIioFile(const QString &name) const
{
    QDir dir("/sys/bus/iio/devices");
    QStringList devices = dir.entryList(QStringList() << "iio:device*",
                                        QDir::Dirs | QDir::NoDotAndDotDot,
                                        QDir::Name);

    for(const QString &device : devices) {
        QString path = dir.absoluteFilePath(device + "/" + name);
        if(QFile::exists(path))
            return path;
    }

    return QString();
}

bool LightSensor::readTextFile(const QString &path, QString *value) const
{
    QFile file(path);

    if(!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;

    *value = QString::fromLocal8Bit(file.readAll());
    file.close();
    return true;
}
