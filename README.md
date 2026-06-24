# 基于 IMX6ULL 的智能家居系统

## 1. 项目简介

本项目基于 **100ASK_IMX6ULL_PRO** 开发板，采用 **ARM Linux + Qt + MQTT** 技术架构，实现智能家居设备的本地监测、触摸屏控制和远程 MQTT 控制。

系统根据当前开发板的实际硬件资源进行了适配和裁剪，主要实现以下功能：

* 板载 LED 灯光控制；
* DHT11 温湿度采集；
* HC-SR501 人体红外感应；
* EEPROM 模块光敏电阻 ADC 采集；
* 28BYJ-48 步进电机窗帘控制；
* Qt 触摸屏本地交互；
* MQTT 环境数据上报和设备远程控制。

系统可通过开发板触摸屏进行本地操作，也可以在开发板联网后，通过 MQTT 平台实现温湿度数据上报、灯光控制和窗帘位置控制。

---

## 2. 项目功能

### 2.1 环境监测

系统支持以下环境信息采集：

* 温度；
* 湿度；
* 光照强度原始值；
* 人体红外感应状态。

其中：

* 温湿度由 DHT11 采集；
* 人体感应由 HC-SR501 采集；
* 光敏电阻通过 ADC1_CH3 接入 SoC ADC，由 Linux IIO 子系统读取。

### 2.2 设备控制

系统支持以下家居设备控制：

* 板载 LED；
* 步进电机窗帘。

步进电机采用角度控制方式，应用层向 `/dev/stepper` 写入 `0～180` 的整数角度，驱动程序将角度转换为步进序列。

### 2.3 本地控制

Qt 应用运行在开发板触摸屏上，用于：

* 显示温湿度；
* 显示光敏电阻 ADC 原始值；
* 显示人体感应状态；
* 控制板载 LED；
* 控制窗帘位置；
* 显示 MQTT 连接和数据状态。

### 2.4 远程控制

系统通过 MQTT 实现：

* DHT11 温湿度数据上报；
* LED 远程开关；
* 窗帘角度远程控制。

---

## 3. 系统架构

系统主要分为以下几个层次：

1. **硬件层**

   包括 IMX6ULL 开发板、DHT11、HC-SR501、光敏电阻、步进电机和电机驱动模块。

2. **设备树层**

   完成 GPIO、pinctrl、中断、ADC 和相关外设节点配置。

3. **Linux 驱动层**

   为 LED、DHT11、HC-SR501 和步进电机提供字符设备或中断驱动接口。

4. **Linux 应用层**

   通过文件 I/O 访问 `/dev` 设备节点和 IIO sysfs 节点。

5. **Qt 界面层**

   提供触摸屏本地监测和控制界面。

6. **MQTT 通信层**

   实现环境数据上报和远程控制命令接收。

---

## 4. 硬件资源

本项目当前保留以下硬件：

| 硬件模块          | 功能       | 接口             |
| ------------- | -------- | -------------- |
| 板载 LED        | 灯光控制     | GPIO           |
| DHT11         | 温湿度采集    | GPIO           |
| HC-SR501      | 人体红外检测   | GPIO 中断        |
| EEPROM 模块光敏电阻 | 光照检测     | ADC1_CH3       |
| 28BYJ-48 步进电机 | 模拟窗帘控制   | 4 路 GPIO       |
| 电机驱动模块        | 步进电机功率驱动 | GPIO 输入        |
| LCD 触摸屏       | Qt 本地交互  | LCD/触摸接口       |
| 网络模块          | MQTT 联网  | 以太网、Wi-Fi 或 4G |

当前工程不再使用以下硬件：

* 独立 IRDA；
* DS18B20；
* 蜂鸣器；
* 继电器；
* MQ135；
* AP3216C；
* SG90 舵机；
* HC-05 蓝牙模块。

未实际连接的硬件不应加载对应驱动，Qt 工程中也不应实例化对应设备类。

---

## 5. 项目目录

```text
smart_home/
├── drivers/
│   ├── led/
│   ├── dht11/
│   ├── sr501/
│   ├── stepper/
│   └── adc_light/
├── qt/
│   └── smarthome/
├── doc/
├── modprobe.sh
├── rmmod.sh
├── 100ask_imx6ull-14x14.dts
└── README.md
```

各目录说明如下：

| 目录或文件                      | 说明                       |
| -------------------------- | ------------------------ |
| `drivers/`                 | Linux 驱动程序和测试程序源码        |
| `drivers/stepper/`         | 步进电机驱动和测试程序              |
| `drivers/adc_light/`       | ADC 光敏电阻测试程序             |
| `qt/smarthome/`            | Qt 智能家居应用源码              |
| `doc/`                     | MQTT 和项目相关文档             |
| `modprobe.sh`              | 驱动模块加载脚本                 |
| `rmmod.sh`                 | 驱动模块卸载脚本                 |
| `100ask_imx6ull-14x14.dts` | 100ASK_IMX6ULL_PRO 设备树源码 |

---

## 6. 关键技术

本项目涉及以下关键技术：

### 6.1 Linux 设备树

* 设备节点定义；
* GPIO 属性配置；
* pinctrl 引脚复用；
* GPIO 中断配置；
* ADC 节点配置；
* 外设节点启用和禁用。

### 6.2 Linux 驱动开发

* GPIO 子系统；
* pinctrl 子系统；
* interrupt 中断子系统；
* input 子系统；
* PWM 子系统；
* regmap 子系统；
* IIO 子系统；
* platform 驱动；
* misc 字符设备；
* 用户空间和内核空间数据交互。

### 6.3 Linux 应用开发

* 文件 I/O；
* 字符设备访问；
* sysfs 和 IIO 节点访问；
* 多线程编程；
* 设备状态采集和控制。

### 6.4 Qt 应用开发

* Qt 交叉编译和移植；
* Qt 控件和界面设计；
* Linux 设备访问；
* 多线程数据采集；
* MQTT 数据显示和控制。

### 6.5 MQTT 通信

* MQTT 客户端连接；
* 主题订阅和发布；
* JSON 数据封装；
* 设备属性上报；
* 云端命令解析。

---

## 7. 100ASK_IMX6ULL_PRO 移植说明

### 7.1 移植目标

原智能家居工程包含较多传感器和执行器。本次移植根据 100ASK_IMX6ULL_PRO 的实际硬件资源进行了裁剪，只保留当前需要使用的模块。

移植后的系统主要包括：

* 板载 LED；
* DHT11；
* HC-SR501；
* ADC 光敏电阻；
* 步进电机窗帘；
* Qt 本地控制；
* MQTT 远程控制。

---

## 8. 设备树修改

设备树文件为：

```text
100ask_imx6ull-14x14.dts
```

主要修改内容如下。

### 8.1 板载 LED

新增 `gpioled` 节点，使用开发板板载 LED。

### 8.2 DHT11

新增 `dht11` 节点，使用：

```text
GPIO4_IO19
```

### 8.3 HC-SR501

新增 `sr501` 节点，使用：

```text
GPIO4_IO22
```

人体红外信号采用双边沿中断触发，以检测人体感应信号的高低电平变化。

### 8.4 步进电机

新增 `stepper` 节点，使用 4 路 GPIO 输出步进时序。

当前 J2 接口对应关系为：

| J2 引脚 | 原功能       | GPIO 复用功能  | 步进电机控制 |
| ----- | --------- | ---------- | ------ |
| J2-5  | SPI1_MOSI | GPIO4_IO27 | IN1    |
| J2-6  | SPI1_MISO | GPIO4_IO28 | IN2    |
| J2-7  | SPI1_SCLK | GPIO4_IO25 | IN3    |
| J2-8  | SPI1_CS0  | GPIO4_IO26 | IN4    |

设备树 GPIO 顺序应与驱动模块输入顺序一致：

```dts
stepper-gpios = <&gpio4 27 GPIO_ACTIVE_HIGH>,
                <&gpio4 28 GPIO_ACTIVE_HIGH>,
                <&gpio4 25 GPIO_ACTIVE_HIGH>,
                <&gpio4 26 GPIO_ACTIVE_HIGH>;
```

由于步进电机占用了原 SPI1 对应引脚，因此应禁用：

```dts
&ecspi1 {
    status = "disabled";
};
```

### 8.5 光敏电阻

在 `&i2c1` 下保留：

```dts
eeprom@50
```

对应 AT24C02 EEPROM 模块。

模块上的光敏电阻接入：

```text
ADC1_CH3
```

设备树中启用：

```dts
&adc1 {
    status = "okay";
};
```

应用层通过以下节点读取：

```text
/sys/bus/iio/devices/iio:device*/in_voltage3_raw
```

### 8.6 禁用 TSC

为避免电阻触摸屏控制器占用 ADC 相关资源，将：

```dts
&tsc {
    status = "disabled";
};
```

不用但可能占用管脚或硬件资源的设备树节点，应明确设置：

```dts
status = "disabled";
```

不能只依赖应用层不访问该设备。

---

## 9. 驱动程序

当前使用以下内核模块：

```text
leddriver.ko
dht11.ko
sr501.ko
stepper.ko
```

模块应放置到：

```text
/lib/modules/$(uname -r)/
```

或其子目录中。

复制模块后执行：

```sh
depmod -a
```

### 9.1 加载驱动

使用 `modprobe` 时，模块名不能带 `.ko` 后缀：

```sh
modprobe leddriver
modprobe dht11
modprobe sr501
modprobe stepper
```

推荐的 `modprobe.sh` 内容：

```sh
#!/bin/sh

modprobe leddriver
modprobe dht11
modprobe sr501
modprobe stepper
```

赋予执行权限：

```sh
chmod +x modprobe.sh
```

执行：

```sh
./modprobe.sh
```

### 9.2 卸载驱动

使用 `rmmod` 时同样建议使用模块名，不带 `.ko`：

```sh
rmmod stepper
rmmod sr501
rmmod dht11
rmmod leddriver
```

推荐的 `rmmod.sh` 内容：

```sh
#!/bin/sh

rmmod stepper
rmmod sr501
rmmod dht11
rmmod leddriver
```

### 9.3 使用 insmod 加载

如果直接通过文件路径加载，则应使用 `insmod`：

```sh
insmod /lib/modules/$(uname -r)/leddriver.ko
insmod /lib/modules/$(uname -r)/dht11.ko
insmod /lib/modules/$(uname -r)/sr501.ko
insmod /lib/modules/$(uname -r)/stepper.ko
```

---

## 10. 步进电机驱动

步进电机驱动源码目录：

```text
drivers/stepper/
```

驱动注册字符设备：

```text
/dev/stepper
```

应用层向设备节点写入一个整数角度：

```text
0～180
```

驱动内部将角度转换为 28BYJ-48 半步控制序列。

### 10.1 编译和测试

```sh
cd drivers/stepper
./run.sh
```

测试 90°位置：

```sh
./stepperAPP /dev/stepper 90
```

如果程序默认设备节点为 `/dev/stepper`，也可以执行：

```sh
./stepperAPP 90
```

测试往返运动：

```sh
./stepperAPP 0
./stepperAPP 90
./stepperAPP 180
./stepperAPP 0
```

驱动内部记录的是估计位置，不包含编码器反馈。因此，即使电机因硬件问题没有实际转动，驱动仍可能认为目标角度已经到达。

重新加载模块可以将驱动内部位置重新初始化为 0：

```sh
rmmod stepper
modprobe stepper
```

### 10.2 硬件注意事项

步进电机工作电流较大，不允许直接由 SoC GPIO 驱动。

应使用专用电机驱动模块，电机侧建议采用独立 5 V 电源，并确保：

```text
开发板 GND
电机驱动模块 GND
外部 5 V 电源 GND
```

三者共地。

如果使用标准 5 线 28BYJ-48，通常应配合 ULN2003 类达林顿阵列驱动板使用。若使用 MX1508 双 H 桥模块，需要确认电机绕组结构及接线方式与驱动方案兼容，不能直接照搬 ULN2003 的 4 相单端驱动接法。

---

## 11. 光敏电阻 ADC

光敏电阻不需要单独编写 `.ko` 驱动。

光敏电阻通过分压电路连接到 SoC ADC，使用 Linux 内核自带 ADC 和 IIO 驱动。

测试程序目录：

```text
drivers/adc_light/
```

编译和运行：

```sh
cd drivers/adc_light
./run.sh
./lightAPP
```

也可以直接读取：

```sh
cat /sys/bus/iio/devices/iio:device*/in_voltage3_raw
```

建议先确认实际的 IIO 设备号：

```sh
for dev in /sys/bus/iio/devices/iio:device*; do
    echo "$dev"
    cat "$dev/name" 2>/dev/null
done
```

然后读取确定的节点，例如：

```sh
cat /sys/bus/iio/devices/iio:device0/in_voltage3_raw
```

当前读取值为 ADC 原始值，并不直接表示照度 lux。

如需得到 lux，需要根据：

* 光敏电阻阻值特性；
* 分压电阻；
* ADC 参考电压；
* 实际光照测量结果；

建立标定换算曲线。

---

## 12. Qt 应用修改

Qt 工程目录：

```text
qt/smarthome/
```

主要修改包括：

* 新增 `stepper.h` 和 `stepper.cpp`；
* 使用步进电机类替代原 `sg90.h` 和 `sg90.cpp`；
* 新增 `lightsensor.h` 和 `lightsensor.cpp`；
* 通过 IIO 节点读取 `in_voltage3_raw`；
* 修改 `widget.cpp` 和 `widget.h`；
* 只初始化当前实际连接的硬件；
* 删除旧硬件类在 `.pro` 文件中的编译配置；
* 保留 MQTT 数据上报和远程控制功能。

当前 Qt 应用只初始化：

* LED；
* DHT11；
* HC-SR501；
* 光敏电阻；
* 步进电机；
* MQTT 客户端。

未实际连接的硬件不能在 Qt 应用中继续实例化，否则会出现设备节点打开失败等问题。

---

## 13. MQTT 配置

MQTT 客户端源码使用：

```text
kawaii-mqtt/mqttclient
```

项目地址：

```text
https://github.com/jiejieTop/mqttclient
```

Qt 工程中保留：

```text
qt/smarthome/mqtt.h
qt/smarthome/mqtt.cpp
qt/smarthome/mqtt_secrets.example.h
qt/smarthome/lib/libmqttclient.so
qt/smarthome/include/
```

真实 MQTT 参数应写入：

```text
qt/smarthome/mqtt_secrets.h
```

该文件应加入 `.gitignore`，不得上传到 GitHub。

仓库中只保留：

```text
mqtt_secrets.example.h
```

作为配置模板。

---

## 14. MQTT 数据格式

### 14.1 数据上报

当前温湿度上报格式：

```json
{
  "method": "report",
  "clientToken": "123",
  "params": {
    "DHT11_T": 25.0,
    "DHT11_H": 70.0
  }
}
```

字段说明：

| 字段        | 说明 |
| --------- | -- |
| `DHT11_T` | 温度 |
| `DHT11_H` | 湿度 |

### 14.2 远程控制

当前支持以下控制字段：

```json
{
  "LED": 1,
  "Curtain": 90
}
```

字段说明：

| 字段        |    范围 | 说明         |
| --------- | ----: | ---------- |
| `LED`     | 0 或 1 | LED 关闭或打开  |
| `Curtain` | 0～180 | 步进电机窗帘目标角度 |

其中：

```text
Curtain = 0
```

表示窗帘起始位置，

```text
Curtain = 180
```

表示窗帘最大目标位置。

---

## 15. 推荐验证流程

### 15.1 确认内核版本

```sh
uname -r
```

### 15.2 更新模块依赖

```sh
depmod -a
```

### 15.3 加载驱动

```sh
./modprobe.sh
```

### 15.4 检查模块

```sh
lsmod | grep -E "leddriver|dht11|sr501|stepper"
```

### 15.5 检查设备节点

```sh
ls -l /dev/led
ls -l /dev/dht11
ls -l /dev/sr501
ls -l /dev/stepper
```

也可以统一执行：

```sh
ls -l /dev/led /dev/dht11 /dev/sr501 /dev/stepper
```

### 15.6 检查 GPIO

```sh
mount -t debugfs none /sys/kernel/debug 2>/dev/null
cat /sys/kernel/debug/gpio
```

步进电机对应的 GPIO 应处于输出状态。

### 15.7 检查光敏电阻

```sh
cat /sys/bus/iio/devices/iio:device*/in_voltage3_raw
```

### 15.8 测试步进电机

```sh
drivers/stepper/stepperAPP /dev/stepper 90
```

### 15.9 测试 LED、DHT11 和 SR501

分别运行对应目录下的测试程序，确认：

* LED 能正常开关；
* DHT11 能读取温湿度；
* SR501 能检测人体状态。

### 15.10 启动 Qt 应用

配置 Qt 运行环境后启动：

```sh
export QT_QPA_PLATFORM=linuxfb:fb=/dev/fb0
export QT_QPA_FONTDIR=/usr/lib/fonts/
export QT_QPA_GENERIC_PLUGINS=tslib:/dev/input/event1

/root/smarthome
```

检查：

* 本地界面是否正常显示；
* 设备节点是否成功打开；
* 温湿度和光敏数据是否刷新；
* LED 和窗帘是否可控制；
* MQTT 是否成功连接；
* MQTT 数据是否正常上报；
* 云端命令是否能够正确下发。

---

## 16. 常见问题

### 16.1 modprobe 提示找不到模块

错误写法：

```sh
modprobe stepper.ko
```

正确写法：

```sh
modprobe stepper
```

`modprobe` 使用模块名，不带 `.ko` 后缀。

如果使用 `.ko` 文件路径，应执行：

```sh
insmod /lib/modules/$(uname -r)/stepper.ko
```

模块复制后应执行：

```sh
depmod -a
```

### 16.2 步进电机程序正常但电机不转

如果：

```sh
time ./stepperAPP /dev/stepper 90
```

运行耗时与理论步进时间接近，且返回值为 0，通常说明应用程序和驱动调用链正常。

此时应重点检查：

* 设备树 GPIO 是否与实际排针一致；
* pinctrl 是否配置正确；
* 原 SPI 节点是否禁用；
* 电机驱动板是否供电；
* 开发板和外部电源是否共地；
* IN1～IN4 顺序是否正确；
* 电机驱动模块是否与电机类型匹配；
* 当前启动的 DTB 是否由修改后的 DTS 编译得到。

### 16.3 第二次发送同一角度没有动作

驱动记录当前位置。

例如第一次发送：

```sh
./stepperAPP 90
```

驱动认为已经到达 90°。

再次发送：

```sh
./stepperAPP 90
```

目标位置和当前位置相同，因此不会再次输出步进动作。

测试时应发送不同角度：

```sh
./stepperAPP 0
./stepperAPP 90
./stepperAPP 180
./stepperAPP 0
```

### 16.4 ADC 节点不存在

检查：

```sh
ls /sys/bus/iio/devices/
```

确认：

* `&adc1` 已启用；
* `&tsc` 已禁用；
* 内核已启用对应 ADC/IIO 驱动；
* 当前启动使用的是修改后的设备树。

---

## 17. GitHub 上传注意事项

以下文件不应上传：

```text
*.ko
*.o
*.cmd
*.mod.c
Module.symvers
modules.order
Makefile.autosave
build/
debug/
release/
*.pro.user
mqtt_secrets.h
```

建议 `.gitignore` 至少包含：

```gitignore
# Kernel build files
*.ko
*.o
*.cmd
*.mod.c
Module.symvers
modules.order
.tmp_versions/

# Qt build files
build-*/
debug/
release/
*.pro.user
*.pro.user.*

# MQTT secrets
mqtt_secrets.h

# Editor and system files
.vscode/
.idea/
.DS_Store
Thumbs.db
```

---

## 18. 参考项目
原智能家居项目:
https://gitee.com/wcg28465/smart_home

MQTT 客户端：

```text
https://github.com/jiejieTop/mqttclient
```

MQTT Broker 可使用腾讯云物联网开发平台，具体产品、设备、主题和鉴权参数应根据实际云端配置填写。

---

## 19. 项目总结

本项目完成了原智能家居示例向 100ASK_IMX6ULL_PRO 开发板的适配，将设备树、Linux 驱动、用户空间测试程序、Qt 界面和 MQTT 通信整合到统一系统中。

通过本项目可以学习和实践：

* IMX6ULL Linux 系统开发；
* Linux 设备树配置；
* GPIO 和中断驱动开发；
* ADC/IIO 数据采集；
* 字符设备驱动；
* Qt 嵌入式应用开发；
* MQTT 物联网通信；
* 嵌入式软硬件联合调试。
