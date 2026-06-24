#include "widget.h"
#include "ui_widget.h"

Widget::Widget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Widget)
{
    ui->setupUi(this);

    ui->sr501Value->setNum(0);

    ui->beepBtn->hide();
    ui->relayBtn->hide();
    ui->irLabel->hide();
    ui->irValue->hide();
    ui->psLabel->hide();
    ui->psValue->hide();
    ui->airLabel->hide();
    ui->airValue->hide();

    ui->label->setText("Curtain");
    ui->alsLabel->setText("Light");

    this->sr501 = new Sr501(this);
    connect(this->sr501, &Sr501::readyReadSr501Data, this, &Widget::sr501Handler);

    this->led = new Led(this);
    connect(ui->ledBtn, &QPushButton::clicked, this, &Widget::ledHandler);

    this->stepper = new Stepper(this);
    int value = this->stepper->getAngle();
    if(value < 0)
        value = 0;

    ui->curtainSlider->setTracking(false);
    ui->curtainSlider->setRange(0, 180);
    ui->curtainSlider->setValue(value);
    ui->curtainBar->setValue(5 * value / 9);
    connect(ui->curtainSlider, &QSlider::valueChanged, this, &Widget::stepperHandler);

    this->lightSensor = new LightSensor(this);
    this->lightSensor->setCapture(true);
    connect(this->lightSensor, &LightSensor::readyReadLightData, this, &Widget::lightSensorHandler);

    this->dht11 = new Dht11(this);
    this->dht11->setCapture(true);
    connect(this->dht11, &Dht11::readyReadDht11Data, this, &Widget::dht11Handler);

    this->mqtt = new MQTT(this);
    this->mqtt->startPublihThread(true);
    connect(this->mqtt, &MQTT::mqttBrokerDataonChanged, this, &Widget::topicHandler);
}

Widget::~Widget()
{
    this->mqtt->startPublihThread(false);
    delete this->mqtt;
    delete this->led;
    delete this->stepper;
    delete this->lightSensor;
    delete this->dht11;
    delete this->sr501;
    delete ui;
}

void Widget::on_ledBtn_clicked()
{
    qDebug() << "LED button clicked";
}

void Widget::ledHandler()
{
    this->led->setLedState(-1);
}

void Widget::stepperHandler(int value)
{
    this->stepper->setAngle(value);
    ui->curtainBar->setValue(5 * value / 9);
}

void Widget::lightSensorHandler()
{
    ui->alsValue->setText(this->lightSensor->lightData());
}

void Widget::sr501Handler(int value)
{
    ui->sr501Value->setNum(value);
}

void Widget::dht11Handler()
{
    ui->rhValue->setText(this->dht11->rhData());
    ui->tempValue->setText(this->dht11->tempData());
}

void Widget::topicHandler(QByteArray message)
{
    QJsonParseError jsonError;
    QJsonDocument document = QJsonDocument::fromJson(message, &jsonError);

    if(document.isNull() || jsonError.error != QJsonParseError::NoError || !document.isObject())
        return;

    QJsonObject object = document.object();

    if(object.contains("LED") && object.value("LED").isDouble())
        this->led->setLedState(object.value("LED").toInt());

    if(object.contains("Curtain") && object.value("Curtain").isDouble()) {
        int value = object.value("Curtain").toInt();
        if(value < 0)
            value = 0;
        else if(value > 180)
            value = 180;

        if(ui->curtainSlider->value() == value)
            this->stepperHandler(value);
        else
            ui->curtainSlider->setValue(value);
    }
}
