/********************************************************************************
** Form generated from reading UI file 'widget.ui'
**
** Created by: Qt User Interface Compiler version 5.12.8
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_WIDGET_H
#define UI_WIDGET_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QHBoxLayout>
#include <QtWidgets/QLabel>
#include <QtWidgets/QProgressBar>
#include <QtWidgets/QPushButton>
#include <QtWidgets/QSlider>
#include <QtWidgets/QSpacerItem>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_Widget
{
public:
    QLabel *title;
    QProgressBar *curtainBar;
    QSlider *curtainSlider;
    QLabel *label;
    QWidget *layoutWidget;
    QHBoxLayout *horizontalLayout;
    QSpacerItem *horizontalSpacer_3;
    QPushButton *ledBtn;
    QSpacerItem *horizontalSpacer;
    QPushButton *beepBtn;
    QSpacerItem *horizontalSpacer_2;
    QPushButton *relayBtn;
    QSpacerItem *horizontalSpacer_4;
    QLabel *irLabel;
    QLabel *irValue;
    QLabel *alsValue;
    QLabel *alsLabel;
    QLabel *psLabel;
    QLabel *psValue;
    QLabel *tempLabel;
    QLabel *tempValue;
    QLabel *rhValue;
    QLabel *rhLabel;
    QLabel *airValue;
    QLabel *airLabel;
    QLabel *sr501Value;
    QLabel *sr501Label;

    void setupUi(QWidget *Widget)
    {
        if (Widget->objectName().isEmpty())
            Widget->setObjectName(QString::fromUtf8("Widget"));
        Widget->resize(800, 480);
        title = new QLabel(Widget);
        title->setObjectName(QString::fromUtf8("title"));
        title->setGeometry(QRect(0, 50, 800, 50));
        QFont font;
        font.setPointSize(25);
        title->setFont(font);
        title->setStyleSheet(QString::fromUtf8(""));
        title->setAlignment(Qt::AlignCenter);
        curtainBar = new QProgressBar(Widget);
        curtainBar->setObjectName(QString::fromUtf8("curtainBar"));
        curtainBar->setGeometry(QRect(150, 230, 500, 32));
        curtainBar->setValue(0);
        curtainSlider = new QSlider(Widget);
        curtainSlider->setObjectName(QString::fromUtf8("curtainSlider"));
        curtainSlider->setGeometry(QRect(150, 280, 500, 40));
        curtainSlider->setMaximum(180);
        curtainSlider->setOrientation(Qt::Horizontal);
        label = new QLabel(Widget);
        label->setObjectName(QString::fromUtf8("label"));
        label->setGeometry(QRect(60, 225, 61, 41));
        QFont font1;
        font1.setPointSize(16);
        label->setFont(font1);
        label->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        layoutWidget = new QWidget(Widget);
        layoutWidget->setObjectName(QString::fromUtf8("layoutWidget"));
        layoutWidget->setGeometry(QRect(0, 140, 801, 52));
        horizontalLayout = new QHBoxLayout(layoutWidget);
        horizontalLayout->setObjectName(QString::fromUtf8("horizontalLayout"));
        horizontalLayout->setContentsMargins(0, 0, 0, 0);
        horizontalSpacer_3 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer_3);

        ledBtn = new QPushButton(layoutWidget);
        ledBtn->setObjectName(QString::fromUtf8("ledBtn"));
        ledBtn->setMinimumSize(QSize(130, 50));
        ledBtn->setFont(font1);

        horizontalLayout->addWidget(ledBtn);

        horizontalSpacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer);

        beepBtn = new QPushButton(layoutWidget);
        beepBtn->setObjectName(QString::fromUtf8("beepBtn"));
        beepBtn->setMinimumSize(QSize(130, 50));
        beepBtn->setFont(font1);

        horizontalLayout->addWidget(beepBtn);

        horizontalSpacer_2 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer_2);

        relayBtn = new QPushButton(layoutWidget);
        relayBtn->setObjectName(QString::fromUtf8("relayBtn"));
        relayBtn->setMinimumSize(QSize(130, 50));
        relayBtn->setFont(font1);

        horizontalLayout->addWidget(relayBtn);

        horizontalSpacer_4 = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);

        horizontalLayout->addItem(horizontalSpacer_4);

        irLabel = new QLabel(Widget);
        irLabel->setObjectName(QString::fromUtf8("irLabel"));
        irLabel->setGeometry(QRect(50, 340, 100, 40));
        irLabel->setFont(font1);
        irLabel->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        irValue = new QLabel(Widget);
        irValue->setObjectName(QString::fromUtf8("irValue"));
        irValue->setGeometry(QRect(160, 340, 80, 40));
        irValue->setFont(font1);
        irValue->setAlignment(Qt::AlignLeading|Qt::AlignLeft|Qt::AlignVCenter);
        alsValue = new QLabel(Widget);
        alsValue->setObjectName(QString::fromUtf8("alsValue"));
        alsValue->setGeometry(QRect(420, 340, 80, 40));
        alsValue->setFont(font1);
        alsValue->setAlignment(Qt::AlignLeading|Qt::AlignLeft|Qt::AlignVCenter);
        alsLabel = new QLabel(Widget);
        alsLabel->setObjectName(QString::fromUtf8("alsLabel"));
        alsLabel->setGeometry(QRect(310, 340, 100, 40));
        alsLabel->setFont(font1);
        alsLabel->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        psLabel = new QLabel(Widget);
        psLabel->setObjectName(QString::fromUtf8("psLabel"));
        psLabel->setGeometry(QRect(560, 340, 100, 40));
        psLabel->setFont(font1);
        psLabel->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        psValue = new QLabel(Widget);
        psValue->setObjectName(QString::fromUtf8("psValue"));
        psValue->setGeometry(QRect(670, 340, 80, 40));
        psValue->setFont(font1);
        psValue->setAlignment(Qt::AlignLeading|Qt::AlignLeft|Qt::AlignVCenter);
        tempLabel = new QLabel(Widget);
        tempLabel->setObjectName(QString::fromUtf8("tempLabel"));
        tempLabel->setGeometry(QRect(29, 400, 51, 40));
        tempLabel->setFont(font1);
        tempLabel->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        tempValue = new QLabel(Widget);
        tempValue->setObjectName(QString::fromUtf8("tempValue"));
        tempValue->setGeometry(QRect(90, 400, 80, 40));
        tempValue->setFont(font1);
        tempValue->setAlignment(Qt::AlignLeading|Qt::AlignLeft|Qt::AlignVCenter);
        rhValue = new QLabel(Widget);
        rhValue->setObjectName(QString::fromUtf8("rhValue"));
        rhValue->setGeometry(QRect(300, 400, 80, 40));
        rhValue->setFont(font1);
        rhValue->setAlignment(Qt::AlignLeading|Qt::AlignLeft|Qt::AlignVCenter);
        rhLabel = new QLabel(Widget);
        rhLabel->setObjectName(QString::fromUtf8("rhLabel"));
        rhLabel->setGeometry(QRect(239, 400, 51, 40));
        rhLabel->setFont(font1);
        rhLabel->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        airValue = new QLabel(Widget);
        airValue->setObjectName(QString::fromUtf8("airValue"));
        airValue->setGeometry(QRect(690, 400, 80, 40));
        airValue->setFont(font1);
        airValue->setAlignment(Qt::AlignLeading|Qt::AlignLeft|Qt::AlignVCenter);
        airLabel = new QLabel(Widget);
        airLabel->setObjectName(QString::fromUtf8("airLabel"));
        airLabel->setGeometry(QRect(589, 400, 91, 40));
        airLabel->setFont(font1);
        airLabel->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);
        sr501Value = new QLabel(Widget);
        sr501Value->setObjectName(QString::fromUtf8("sr501Value"));
        sr501Value->setGeometry(QRect(490, 400, 80, 40));
        sr501Value->setFont(font1);
        sr501Value->setAlignment(Qt::AlignLeading|Qt::AlignLeft|Qt::AlignVCenter);
        sr501Label = new QLabel(Widget);
        sr501Label->setObjectName(QString::fromUtf8("sr501Label"));
        sr501Label->setGeometry(QRect(429, 400, 51, 40));
        sr501Label->setFont(font1);
        sr501Label->setAlignment(Qt::AlignRight|Qt::AlignTrailing|Qt::AlignVCenter);

        retranslateUi(Widget);

        QMetaObject::connectSlotsByName(Widget);
    } // setupUi

    void retranslateUi(QWidget *Widget)
    {
        Widget->setWindowTitle(QApplication::translate("Widget", "Widget", nullptr));
        title->setText(QApplication::translate("Widget", "\345\237\272\344\272\216IMX6ULL\347\232\204\346\231\272\350\203\275\345\256\266\345\261\205\347\263\273\347\273\237", nullptr));
        label->setText(QApplication::translate("Widget", "\347\252\227\345\270\230", nullptr));
        ledBtn->setText(QApplication::translate("Widget", "\347\201\257\345\205\211", nullptr));
        beepBtn->setText(QApplication::translate("Widget", "\351\227\250\351\223\203", nullptr));
        relayBtn->setText(QApplication::translate("Widget", "\351\227\250\351\224\201", nullptr));
        irLabel->setText(QApplication::translate("Widget", "\347\272\242\345\244\226\345\274\272\345\272\246", nullptr));
        irValue->setText(QString());
        alsValue->setText(QString());
        alsLabel->setText(QApplication::translate("Widget", "\345\205\211\347\205\247\345\274\272\345\272\246", nullptr));
        psLabel->setText(QApplication::translate("Widget", "\346\216\245\350\277\221\350\267\235\347\246\273", nullptr));
        psValue->setText(QString());
        tempLabel->setText(QApplication::translate("Widget", "\346\270\251\345\272\246", nullptr));
        tempValue->setText(QString());
        rhValue->setText(QString());
        rhLabel->setText(QApplication::translate("Widget", "\346\271\277\345\272\246", nullptr));
        airValue->setText(QString());
        airLabel->setText(QApplication::translate("Widget", "\347\251\272\346\260\224\350\264\250\351\207\217", nullptr));
        sr501Value->setText(QString());
        sr501Label->setText(QApplication::translate("Widget", "\346\234\211\344\272\272", nullptr));
    } // retranslateUi

};

namespace Ui {
    class Widget: public Ui_Widget {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_WIDGET_H
