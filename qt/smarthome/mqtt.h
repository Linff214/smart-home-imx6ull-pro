#ifndef MQTT_H
#define MQTT_H

#include <QObject>
#include <QThread>
#include <QString>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdlib.h>
#include <pthread.h>
#include "mqtt_config.h"
#include "mqtt_log.h"
#include "mqttclient.h"
#include "dht11.h"

class MQTT : public QThread
{
    Q_OBJECT
public:
    explicit MQTT(QObject *parent = nullptr);
    ~MQTT();
    void run() override;
    void startPublihThread(bool flag);

signals:
    void mqttBrokerDataonChanged(QByteArray Payload);

private:
    mqtt_client_t* client;
    bool publishing;
    const char* host_address    =  "MUZ0BG0RK2.iotcloud.tencentdevices.com";
    const char* port            =  "1883";
    const char* client_id       =  "MUZ0BG0RK2dev01";
    const char* user_name       =  "MUZ0BG0RK2dev01;12010126;83T56;2697957733";
    const char* password        =  "f5f5bd1365afd5de1b87b459c85c80008f4fc1eff129de43f4a0a061dae140b6;hmacsha256";
    const char* topic_subscribe =  "$thing/down/property/MUZ0BG0RK2/dev01";
    const char* topic_publish   =  "$thing/up/property/MUZ0BG0RK2/dev01";

    static MQTT* instance;
    static void topic_handler(void* client, message_data_t* msg);
};

#endif // MQTT_H
