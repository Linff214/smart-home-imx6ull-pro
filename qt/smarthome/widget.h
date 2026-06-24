#ifndef WIDGET_H
#define WIDGET_H

#include <QWidget>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QDebug>
#include "led.h"
#include "stepper.h"
#include "lightsensor.h"
#include "dht11.h"
#include "sr501.h"
#include "mqtt.h"

QT_BEGIN_NAMESPACE
namespace Ui { class Widget; }
QT_END_NAMESPACE

class Widget : public QWidget
{
    Q_OBJECT

public:
    Widget(QWidget *parent = nullptr);
    ~Widget();

private slots:
    void ledHandler(void);
    void stepperHandler(int value);
    void lightSensorHandler(void);
    void dht11Handler(void);
    void sr501Handler(int value);
    void topicHandler(QByteArray message);
    void on_ledBtn_clicked();

private:
    Ui::Widget *ui;
    Led* led;
    Stepper* stepper;
    LightSensor* lightSensor;
    Dht11* dht11;
    Sr501* sr501;
    MQTT* mqtt;
};
#endif // WIDGET_H
