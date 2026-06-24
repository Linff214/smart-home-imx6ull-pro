#include "mqtt.h"

MQTT* MQTT::instance = NULL;

MQTT::MQTT(QObject *parent) : QThread(parent)
{
    printf("\nwelcome to mqtt\n");

    publishing = false;

    mqtt_log_init();
    client = mqtt_lease();

    mqtt_set_host(client, this->host_address);
    mqtt_set_port(client, this->port);
    mqtt_set_client_id(client, this->client_id);
    mqtt_set_user_name(client, this->user_name);
    mqtt_set_password(client, this->password);
    mqtt_set_clean_session(client, 1);

    mqtt_connect(client);
    mqtt_subscribe(client, this->topic_subscribe, QOS0, this->topic_handler);

    instance = this;
}

MQTT::~MQTT()
{
    startPublihThread(false);
    mqtt_disconnect(client);
    mqtt_release(client);
}

void MQTT::run()
{
    mqtt_message_t msg;
    memset(&msg, 0, sizeof(msg));

    sleep(1);
    mqtt_list_subscribe_topic(client);

    while(publishing) {
        QString strTemp = Dht11::tempData();
        QString strRh = Dht11::rhData();
        double tempValue = strTemp.section(' ', 0, 0).trimmed().toDouble();
        double rhValue = strRh.section(' ', 0, 0).trimmed().toDouble();

        QJsonObject paramsObj;
        paramsObj.insert("DHT11_T", tempValue);
        paramsObj.insert("DHT11_H", rhValue);

        QJsonObject rootObj;
        rootObj.insert("method", "report");
        rootObj.insert("clientToken", "123");
        rootObj.insert("params", paramsObj);

        QJsonDocument rootDoc(rootObj);
        QByteArray payload = rootDoc.toJson(QJsonDocument::Compact);

        msg.payload = (void*)payload.data();
        msg.payloadlen = payload.size();
        msg.qos = QOS0;
        mqtt_publish(client, this->topic_publish, &msg);

        sleep(1);
    }
}

void MQTT::startPublihThread(bool flag)
{
    if(flag) {
        if(!this->isRunning()) {
            publishing = true;
            this->start();
        }
    } else {
        publishing = false;
        if(this->isRunning())
            this->wait(2000);
    }
}

void MQTT::topic_handler(void *client, message_data_t *msg)
{
    (void)client;

    MQTT_LOG_I("-----------------------------------------------------------------------------------");
    MQTT_LOG_I("%s:%d %s()...\ntopic: %s\nmessage:%s",
               __FILE__, __LINE__, __FUNCTION__,
               msg->topic_name, (char*)msg->message->payload);
    MQTT_LOG_I("-----------------------------------------------------------------------------------");

    if(instance == NULL)
        return;

    QByteArray payload((char*)msg->message->payload, msg->message->payloadlen);
    QJsonParseError jsonError;
    QJsonDocument document = QJsonDocument::fromJson(payload, &jsonError);

    if(document.isNull() || jsonError.error != QJsonParseError::NoError || !document.isObject())
        return;

    QJsonObject object = document.object();
    if(!object.contains("method") || object.value("method").toString() != "control")
        return;

    QJsonValue value = object.value("params");
    if(!value.isObject())
        return;

    QJsonDocument paramsDoc(value.toObject());
    emit instance->mqttBrokerDataonChanged(paramsDoc.toJson(QJsonDocument::Compact));
}
