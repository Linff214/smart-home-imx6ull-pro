## 一、网络基础知识

如果只是实现局域网内使用手机控制开发上的设备，只需要开发板和手机就可以：

![](./assets/07_hardware_block.png)	

要实现拿着手机在任何地方都可以控制家里的开发板，需要考虑更多：<font color='red'>需要引入服务器</font>。



### 1. 网络基础知识

#### 1.1 IP和端口的作用

先讲讲网络传输时，怎么表示“自己”、“对方”：

* IP
* 端口

![image-20220215135512990](./assets/01_ip_port.png)

#### 1.2 公网IP不够用

IP和端口都很重要，但是IP不够用：

* 在家里，在公司里，<font color='red'>只有路由器才有公网IP</font>
* 其他电脑都只是局域网IP，比如192.168.x.x
* 你家里的电脑，公司的电脑，IP都是192.168.0.100，但是它们并没有冲突：因为它们处于不用的局域网
* 局域网里的电脑要访问公网(物联网)，怎么办？要路由器帮忙！

![image-20220215135636302](./assets/02_router.png)

#### 1.3 对外访问时，路由器来帮忙

IP和端口都很重要，但是IP不够用：

* 主机A的局域网IP是10.1.1.100，它使用端口1025，去访问公网211.100.7.34
* 但是它没有公网IP，跟路由器说：哥们，帮帮忙
* 路由器就把数据包里的(10.1.1.100:1025)改成自己的IP和端口(162.105.176.65:16384)，发出伪造的数据包
* 服务器收到后，返回数据给(162.105.176.65:16384)，这是路由器
* 路由器收到数据后查表：
  * 这是主机A要我取的数据，
  * 于是把数据包里的目的(162.105.176.65:16384)改为(10.1.1.100:1025)，
  * 并发给主机A

* 主机A收到数据



![image-20220215135912817](./assets/03_lan_to_wan.png)



从这个过程可以知道：

* 局域网的电脑，借助路由器，可以访问公网
* 需要局域网内的电脑主动发起网络连接
* 公网无法主动访问局域网内的电脑
  * 你访问谁呢？在路由器里都没有记录，丢掉
  * 这可以保护局域网内的电脑，比如前两年爆发的勒索病毒
  * 但是也造成了：我在公司里无法访问家里的开发板



#### 1.4 对外访问时，访问谁？

下图中：手机怎么才能访问到开发板？

* 手机不知道开发板的IP，即使知道也没有意义：开发板的IP是私网IP
* 手机怎么访问开发板？

![image-20220215140544101](./assets/04_how_to_get_another.png)



中间要放入服务器：

![image-20220215140848273](./assets/05_server.png)



### 2. 双方怎么传输数据

#### 2.1 通过服务器中转

##### 2.1.1 硬件上

![image-20220215140848273](./assets/05_server.png)

##### 2.1.2 协议上

有很多选择，对于MQTT，它更适合物联网。

![image-20220215141517673](./assets/06_mqtt.png)

## 二、MQTT

### 1. MQTT概述

​		**<font color='blue'>MQTT 是一种基于客户端服务端架构的发布/订阅模式的消息传输协议。</font>**它的设计思想是轻巧、开放、简单、规范，易于实现。这些特点使得它对很多场景来说都是很好的选择，特别是对于受限的环境如机器与机器的通信（M2M）以及物联网环境（IoT）。



#### 1.1 形象地理解三个角色

MQTT通信模型示意图如下：

![image-20220223165716793](./assets/01_mqtt_block.png)

使用电视台、记者、观众三个角色来类比更容易理解：

* 电视台：在MQTT里被称为服务器(broker)，有如下作用
  * 接受来自客户的网络连接； // 记者/观众连接进电视台
  * 接受客户发布的应用信息； // 接受记者发布的消息
  * 处理来自客户端的订阅和退订请求； // 处理观众的订阅、退订请求
  * 向订阅的客户转发应用程序消息         // 给观众转发记者报道的消息
* 记者和观众都是客户端，记者也可以当观众，观众也可以当记者，有如下作用：
  * 发布信息； // publish，记者
  * 订阅消息；// Subscribe ，观众
  * 退订或删除消息；
  * 断开与服务器连接  

![image-20220223172503318](./assets/02_cctv.png)

#### 1.2 消息的传递

还是以日常生活为例，提几个问题：

* 观众：我只关心财经新闻，那么只订阅"财经新闻"，不订阅"体育新闻"
* 记者：我是财经记者，我可以发布"财经新闻"，不发布"体育新闻"

这个过程中，引入两个概念：

* 主题(Topic)：是财经类的？还是体育类的？
* 消息(Message)：具体的新闻信息



具体的流程是这样的：

* 观众打电话到电视台：connect
* 观众向电视台订阅"财经新闻": Subscribe 某个 Topic
* 记者打电话到电视台：connect
* 记者向电视台发布"财经新闻"：Publish某个Topic的某个Payload
* 电视台向"订阅了财经新闻的观众"发布"某条消息"：Publish某个Payload给Subscriber

整个过程中，电视台和记者、电视台和观众直接的电话要保存连接状态，还要时不时确认一下：

* 记者要时不时给电视台喊一声"喂"：确保电视台还正常
* 观众要时不时给电视台喊一声"喂"：确保电视台还正常



**<font color='blue'>整个过程中，为了确保 server、client 是保持连接的，client 要时不时的发送 心跳数据包给服务器，这样一方面证明自己还在线，一方面确认服务器还在线。</font>** （MQTT 心跳机制）

![image-20250622112614295](./assets/image-20250622112614295.png)	

```c
/* 开发板客户端程序怎么写（开发板既作为发布者，也作为订阅者）*/
// 发布线程
void* mqtt_publish_thread(void* arg)
{   
    while (1) {
        // 读取 sensor 数据
        
        // 向服务端发布消息
    }
}

// 订阅线程
void* mqtt_subscibe_thread(void* arg)
{
    while (1) {
        // 等待消息
        
        // 处理消息
    }
}

int main()
{
    // 一、初始化
    
    // 二、连接到 MQTT 服务端
    
    // 三、订阅主题
    
    // 四、创建发布线程和订阅线程
    
    // 五、进入主循环
    while (1) {
        sleep(1);
    }
    
    // 六、清理资源
    // ...
}
```



### 2. MQTT协议

#### 2.1 MQTT 通信基本原理  

​		**<font color='blue'>MQTT 是一种基于客户端-服务端架构发布/订阅模式的消息传输协议。</font>**所以在 MQTT 协议通信中，有两个最为重要的角色，它们便是<font color='red'>服务端</font>和<font color='red'>客户端</font>。  

​		:one: 服务端

​		MQTT 服务端通常是一台服务器（broker），它是 MQTT 信息传输的枢纽，负责将 MQTT 客户端发送来的信息传递给 MQTT 客户端； MQTT 服务端还负责管理 MQTT 客户端，以确保客户端之间的通讯顺畅，保证 MQTT 信息得以正确接收和准确投递。

​		:two: 客户端

​		MQTT 客户端可以向服务端发布信息，也可以从服务端收取信息。<font color='red'>而客户端要想从服务端收取信息，则首先要向服务端“订阅”信息。</font>“订阅”信息这一操作很像我们在使用微信时“关注”了某个公众号，当公众号的作者发布新的文章时，微信官方会向关注了该公众号的所有用户发送信息，告诉他们有新文章更新了，以便用户查看。  

​		:three: **MQTT 主题**  

​		如前所述，客户端想要从服务器获取信息，首先需要订阅信息，那客户端如何订阅信息呢？  答案是 MQTT 主题。

​		**<font color='blue'>“主题”在 MQTT 通信中是一个非常重要的概念，客户端发布信息以及订阅信息都是围绕“主题”来进行的，并且 MQTT 服务端使用“主题”来对 MQTT 消息进行管理的。</font>**

​		客户端发布消息时需要为消息指定一个“主题”，表示将消息发布到该主题；而对于订阅消息的客户端来说，可通过订阅“主题”来订阅消息，这样当其它客户端向该主题发布消息时， MQTT 服务端就会将该主题的信息发送给该主题的订阅者（客户端）。

​		![QQ_1750571004237](./assets/QQ_1750571004237.png)	  

​		需要注意的是， MQTT 客户端在通信时，角色往往不是单一的，一个客户端既可以作为信息发布者也可以同时作为信息订阅者。如下图所示  

​		![QQ_1750571086404](./assets/QQ_1750571086404.png)	

​		开发板 client 作为“芯片温度”主题的发布者，同时作为“LED控制”主题的订阅者。



#### 2.2 连接 MQTT 服务端

​		<font color='red'>MQTT 客户端之间想要通信，必须要通过 MQTT 服务端。所以，客户端无论是发布信息还是订阅信息都必须先连接到服务端。</font>下面我们来看一下，客户端连接服务端的详细过程 ：

​		首先，客户端向服务端发送连接请求（也就是发送一个 CONNECT 报文/数据包）；服务端收到连接请求后，会向客户端发送连接确认（也就是发送一个 CONNACK 报文/数据包）。以上就是 MQTT 客户端连接 MQTT 服务端的步骤。

![QQ_1750572367636](./assets/QQ_1750572367636.png)

![QQ_1750572383061](./assets/QQ_1750572383061.png)	

![QQ_1750576676916](./assets/QQ_1750576676916.png)		



![QQ_1750576708176](./assets/QQ_1750576708176.png)	



#### 2.3 断开连接

​		当 MQTT 客户端连接到服务端之后，在后续的通信过程中，如果客户端想要断开与服务端的连接，此时客户端可以主动向服务端发送一个 DISCONNECT 报文来断开与服务端的连接，如下图所示：  

​		![QQ_1750575192254](./assets/QQ_1750575192254.png)	



#### 2.4 发布消息、订阅主题与取消订阅主题  

​		当客户端连接到服务端之后，就可以发布消息或订阅主题了。  

##### 2.4.1 发布消息

​		当客户端连接到服务端之后，就可以发布消息了。<font color='red'>需要注意的是，发布消息必须指定一个主题。</font>MQTT 服务端通过主题来确定将消息转发给哪些客户端（订阅了该主题的客户端）。

​		<font color='blue'>MQTT 客户端向服务端发布消息其实就是向服务端发送一个 PUBLISH 报文，服务端收到客户端发送过来的 PUBLISH 报文之后，会向发送方回复一个报文。根据 QoS 的不同，回复的报文类型也是不同的，并且整个发布消息的过程也将会有所区别；</font>比如对于 QoS=1 时，客户端向服务端发送 PUBLISH 报文，服务端收到 PUBLISH 报文之后会向发送方回复 PUBACK 报文；而对于 QoS=2 的情况，将会更加复杂，后续再学习。  

​		![QQ_1750576627782](./assets/QQ_1750576627782.png)	



##### 2.4.2 订阅主题

​		当客户端连接到服务端后，除了可以发布消息，也可以接收消息。<font color='red'>需要注意的是，客户端要想接收消息，必须先要订阅该消息的主题。</font>这样，当有客户端向该主题发布消息后，订阅了该主题的客户端就能接收到消息了 ，

​		客户端要想订阅主题，首先要向服务端发送主题订阅请求（通过向服务端发送 SUBSCRIBE  报文）。一个 SUBSCRIBE 报文包含一个或者多个主题名。也就是说，一个 SUBSCRIBE 报文可以订阅一个或者多个主题。此外，每一个 SUBSCRIBE 报文还包含有“报文标识符”。报文标识符可用于对 MQTT 报文进行标识。不同的 MQTT 报文所拥有的标识符不同。 MQTT 设备可以通过该标识符对 MQTT 报文进行甄别和管理。  

​		当客户端向服务端发送 SUBSCRIBE 报文（订阅请求报文），服务端接收到 SUBSCRIBE 报文之后会向客户端回复一个SUBACK 报文（订阅确认报文），如下图所示：

![QQ_1750578019966](./assets/QQ_1750578019966.png)	

​		SUBACK 报文包含“订阅返回码”和“报文标识符”这两个信息。“订阅返回码”用于告知客户端是否成功订阅了主题。  

​		![QQ_1750578271205](./assets/QQ_1750578271205.png)	

​		由上表可知，当 returnCode=0、 1 或 2 这三种情况时，都表示订阅成功；具体返回的数字是多少，根据订阅主题时 QoS 的不同，服务端的返回码也会有所不同！  

##### 2.4.3 取消订阅主题

​		客户端订阅了某一主题之后，可以随时取消订阅。

​		客户端通过向服务端发送一个 UNSUBSCRIBE 报文（取消订阅请求报文）来取消订阅主题，当服务端接收到 UNSUBSCRIBE报文后，会向发送发回复一个 UNSUBACK 报文（取消订阅确认报文），如下图所示：

![QQ_1750578417670](./assets/QQ_1750578417670.png)	

​		UNSUBSCRIBE 报文包含“取消订阅的主题名”和“报文标识符”。一个 UNSUBSCRIBE 报文可以包含多个取消订阅的主题名。UNSUBACK 报文包含客户端所发送的“取消订阅报文标识符”，当客户端接收到 UNSUBACK 报文后就表示取消订阅主题成功了。    



#### 2.5 MQTT 主题

​		如前所述，**<font color='blue'>“主题”在 MQTT 通信中是一个非常重要的概念，客户端发布信息以及订阅信息都是围绕“主题”来进行的，并且 MQTT 服务端使用“主题”来对 MQTT 消息进行管理。</font>**		

##### 2.5.1 主题的格式

​		MQTT 主题其实就是一个字符串，比如： "myTopic"、 "currentTemp"、 "LEDControl"等，虽然看起来简单，但是有几个点需要大家注意一下：  

- **主题是区分大小写的。** 比如"LEDControl"和"ledControl"是两个不同的主题  
- **主题可以使用空格。** 比如"LED Control"，但是建议尽量不要使用空格。
- **不要使用中文主题。** 



##### 2.5.2 主题分级

​		MQTT协议为了更好的对主题进行管理，支持主题分级，对主题进行分级处理，各个级别之间使用" / "符号进行分隔。如下所示：

```c
"home/sensor/kitchen/temperature"
"home/sensor/kitchen/brightness"
"home/sensor/bedroom/temperature"
"home/sensor/bedroom/brightness"
    
// 在以上示例中一共有四级主题，分别是第 1 级 home、第 2 级 sensor、...
```

​		需要注意的是，主题名称不要使用" / "开头，比如： "/home/sensor/led/brightness"这样是不行的。



##### 2.5.3 主题的注意事项

###### A 以$开头的主题  

​		以 $ 号开头的主题是 MQTT 服务端保留的特殊主题，客户端不可随意订阅或向其发布信息，比如：

```c
"$SYS/monitor/Clients"
"$SYS/monitor/+"
"$SYS/#"
```

###### B 不要使用“/”作为主题开头  

###### C 主题中不要使用空格  

###### D 主题尽量使用 ASCII 字符  



#### 2.6 Qos

​		**<font color='blue'>QoS （服务质量）用于告诉客户端或服务端哪些信息是重要信息，需要准确无误的传输、不可丢失；哪些信息不是那么重要，即使在传输过程中丢失也无妨！</font>**  

​		MQTT 协议有三种服务质量等级：

​		:one: QoS = 0：最多发一次；

​		:two: QoS = 1：最少发一次；

​		:three: QoS = 2：保证收一次。

​		对于较为重要的 MQTT 消息，我们通常会选择 QoS>0 的服务级别（即 QoS 为 1 或 2）。Qos 越大，服务质量越高（越安全），但是也越慢。

##### 2.6.1 QoS = 0：最多发一次

​		QoS = 0：最多发一次。也就是说发送端（MQTT 客户端或者 MQTT 服务端）一旦发送完消息后，就不管了，发送端不会检查发出的消息能否被正确接收到。消息能否成功传输全看网络环境是否稳定 。



##### 2.6.2 QoS = 1：最少发一次

​		QoS = 1：最少发一次。也就是说发送端在消息发送完成后，会检查接收端是否已经成功接收到了消息，如下图所示：  

​		![QQ_1750685130362](./assets/QQ_1750685130362.png)	

​		发送端向接收端发送 PUBLISH 报文，当接收端收到 PUBLISH 报文后会向发送端回复一个 PUBACK 报文，如果发送端收到 PUBACK 报文，那么它就知道消息已经被接收端成功接收！

​		假如过了一段时间后，发送端没有收到 PUBACK 报文，那么发送端会再次发送消息（发送 PUBLISH报文），然后再次等待接收端的 PUBACK 确认报文。因此，当 QoS=1 时，发送端在一定时间内没有收到接收端的 PUBACK 确认报文，会重复发送同一条消息。

​		所以 QoS=1 时，每一条消息就至少会传输一次，但也可能会重复传输多次。当发送端重复发送一条消息时，会将 PUBLISH 报文中的 dup 标志设置为 true。这就是为了告诉接收端，此消息为重复发送的消息，那么我们的 MQTT 客户端在接收到消息之后，可以去判断 dup 标志以确定此消息是否为重复消息。

​		<font color='red'>注意： Qos=1 时， MQTT 服务器是不会进行去重的，只要发送端没有收到 PUBACK 报文，就会重发消息；接收端不会根据 dup 标志的值进行去重（也就是说协议本身不会去重），需要我们的客户端应用程序去进行判断、处理。</font>



##### 2.6.3 QoS = 2：保证收一次

​		QoS = 2：保证收一次。当 Qos = 2 时， MQTT 协议可以保证接收端只接收一次消息。<font color='red'>（注意是只接收到一次，在 QoS=1 的情况下，接收端接收到消息的次数可能不止一次： >=1）  </font>

 

##### 2.6.4 如何设置 Qos ?

​		PUBLISH 报文中包含了 qos 参数，用于设置客户端发布消息时使用的 QoS 级别；同理， SUBSCRIBE 报文中也包含了 qos 参数，用于设置客户端订阅主题时使用的QoS 级别。

​		也就是说，无论是发布还是订阅，都可以使用数据包中的 qos 参数设置 QoS 级别。  

​		<font color='red'>需要注意的是，要想实现 QoS>0 的 MQTT 通信，客户端在连接服务端时必须要将 cleanSession 设置为 false。 </font> 



##### 2.6.5 服务质量降级  

​		假如客户端在发布消息和订阅主题时使用不同级别的 QoS，将会发生什么情况呢。如下图所示，假如客户端 A 发布到主题 1 的消息是采用 QoS=2，而客户端 B 订阅主题 1 采用 QoS = 1。那么服务端该如何来应对这一情况呢？  

![QQ_1750687485926](./assets/QQ_1750687485926.png)

​		在这种情况下，服务端会使用较低级别 QoS 来提供服务。如上图所示，虽然 A 发送到主题 1 的消息采用 QoS 为 2，但是服务端发送主题 1 的消息给 B 时，采用的 QoS 为 1。这是因为 B 在订阅主题 1 时采用的QoS 为 1。

​		总之，对于发布和订阅消息的客户端，服务端会主动采用较低级别的 QoS 来实现消息传输



#### 2.7 保留消息

​		MQTT 发布消息时， PUBLISH 报文中有一个 retain 标志，是一个布尔值，当 retain 设置为true 时表示保留消息，如果设置为 false 表示不保留消息。

​		保留标志就是让服务端对客户端发布的消息进行保留，如果有其它客户端订阅了该消息对应的主题时，服务端会立即将保留消息推送给订阅者，而不必等到发布者向主题发布新消息时订阅者才会收到消息。  



#### 2.8 MQTT 心跳机制

​		**<font color='blue'>MQTT 心跳机制其实就是用来判断客户端与服务端是否保持连接。</font>**客户端在没有向服务端发送信息时（空闲时），需要定时向服务端发送一个心跳数据包，这个心跳数据包也被称作心跳请求，心跳请求的作用正是用于告知服务端，当前客户端依然在线，服务端在收到客户端的心跳请求后，会回复一条消息，这条回复消息被称作心跳响应。客户端也可以通过心跳响应来判断服务端是否在线。

​		![QQ_1750687831307](./assets/QQ_1750687831307.png)	



#### 2.9 MQTT 遗嘱机制

​		MQTT 客户端断开与服务端的连接有两种方式：

- 客户端主动向服务端发送 DISCONNECT 报文，请求断开连接；
- 客户端意外掉线，即被动与服务端断开了连接。

​		针对这种意外掉线的情况， MQTT 协议使用遗嘱机制来管理客户端。 MQTT 协议允许客户端在“活着”的时候写好遗嘱，这样一旦客户端**<font color='red'>意外掉线</font>**，服务端就可以将客户端的遗嘱公之于众。 需要注意的是，只有客户端**<font color='red'>意外掉线</font>**时，服务端才会将客户端的遗嘱公布。

​		什么是意外掉线呢？除了客户端主动向服务端发送 DISCONNECT 报文请求断开连接之外，都属于意外掉线。比如，网络不稳定、客户端设备没电关机了等。





## 三、MQTT 源码分析

分析源码：`mqttclient\test\emqx\test.c`

参考资料：

* kawaii-mqtt源码：

  * 作者发布源码：https://github.com/jiejieTop/mqttclient
  * 大牛维护的：https://github.com/longtengmcu/kawaii-mqtt

* 博客

  * 作者博客：

    * [你不得不看的图文并茂的MQTT协议通信过程！！！](https://jiejie.blog.csdn.net/article/details/106737995?spm=1001.2014.3001.5502)
    * [MQTT协议简介及协议原理](https://jiejie.blog.csdn.net/article/details/106732811?spm=1001.2014.3001.5502)
    * [mqttclient设计与实现方式](https://blog.csdn.net/jiejiemcu/article/details/106773181?spm=1001.2014.3001.5501)
  * 大牛笔记：
    * [记一次解决MQTT软件包内存泄露的心路历程](https://python.iitter.com/other/90280.html)

* APP

  * https://mosquitto.org/download/
  * https://mqttx.app/zh

  

### 1. MQTT客户端功能

以"记者-电视台-观众"的模式来理解，客户端具体的流程是这样的：

* 客户端1：观众打电话到电视台：connect
* 客户端1：观众向电视台订阅"财经新闻": Subscribe 某个 Topic
* 客户端2：记者打电话到电视台：connect
* 客户端2：记者向电视台发布"财经新闻"：Public某个Topic的某个Playload
* 服务器：电视台向"订阅了财经新闻的观众"发布"某条消息"：Public某个Playload给Subscriber

整个过程中，电视台和记者、电视台和观众直接的电话要保存连接状态，还要时不时确认一下：

* 记者要时不时给电视台喊一声"喂"：确保电视台还正常
* 观众要时不时给电视台喊一声"喂"：确保电视台还正常



### 2. 客户端软件如何实现

* 连接服务器
* 订阅：
  * 发布订阅请求，等待回应
  * 循环：读取Publish信息(得到订阅的信息)，处理
* 发布：
  * 发送数据包即可
* PING
  * 循环：确保自己、对方还活着
  * mqtt_packet_handle > mqtt_keep_alive



需要一个循环！



### 3. 程序分层

至少可以分为3层：

* 最上层：APP
* 中间层：MQTT
* 平台层：实现多线程、定时器、网卡收发数据



### 4. 情景分析

#### 4.1 连接服务器

函数调用过程：

```c
main
    client = mqtt_lease();
    mqtt_set_port(client, "1883");
    mqtt_set_host(client, "www.jiejie01.top");

	mqtt_connect(client);
		mqtt_connect_with_results(c);
		    rc = network_init(c->mqtt_network, c->mqtt_host, c->mqtt_port, NULL);
		    rc = network_connect(c->mqtt_network);
					nettype_tcp_connect(n);	
						platform_net_socket_connect
```



#### 4.2 创建线程

调用过程：

```c
main
	mqtt_connect(client);
		mqtt_connect_with_results(c);
		    rc = network_init(c->mqtt_network, c->mqtt_host, c->mqtt_port, NULL);
		    rc = network_connect(c->mqtt_network);

            /* send connect packet */
            if ((rc = mqtt_send_packet(c, len, &connect_timer)) != MQTT_SUCCESS_ERROR)
                goto exit;

		    if (mqtt_wait_packet(c, CONNACK, &connect_timer) == CONNACK) {
            }

            /* connect success, and need init mqtt thread */
            c->mqtt_thread= platform_thread_init("mqtt_yield_thread", mqtt_yield_thread,c, ...);

```

![QQ_1750859979686](./assets/QQ_1750859979686.png)	



#### 4.3 发布消息

调用过程：

```c
main
    res = pthread_create(&thread1, NULL, mqtt_publish_thread, client);
				mqtt_publish_thread
                    mqtt_publish(client, "topic1", &msg);

// 1. 构造消息
mqtt_message_t msg;
memset(&msg, 0, sizeof(msg));
msg.payload = (void *) buf;
msg.payloadlen = xxx;

mqtt_publish(client, "topic1", &msg);
	// 1.1 根据MQTT协议构造数据包

    // 1.2 根据平台相关的函数发送数据包
    mqtt_send_packet
        network_write
        	nettype_tcp_write
        		platform_net_socket_write_timeout
```



#### 4.4 最复杂：订阅消息

消息何时到来？不知道！

所以，必定是某个内核线程不断查询网卡：

* 读网卡数据

  * 得到数据的话就判断、处理

  

![image-20220224153119528](./assets/12_use_mqtt.png)

从上述代码中，提2个问题：

​	![image-20220224102649968](./assets/03_questions.png)



答案：

​	![image-20220224102759847](./assets/04_mqtt_thread.png)



kawaii-mqtt内部处理都是使用mqtt_yield_thread线程来处理：

![image-20220224113320679](./assets/06_mqtt_yield_thread.png)

主要函数是mqtt_yield：

​	![image-20220224113614150](./assets/07_mqtt_yield.png)



mqtt_yield里的核心函数是对数据包的处理：mqtt_packet_handle

​	![image-20220224113825478](./assets/08_mqtt_packet_handle.png)



​	![image-20220224163752217](./assets/05_internal.png)





## 四、在开发板上中使用MQTT

### 1. 使用库

​		首先，下载 kawaii-mqtt 源码，根据源码的 Readme 交叉编译得到头文件和库文件，如下所示：

​		![QQ_1751718840458](./assets/QQ_1751718840458.png)	

​		然后，将所有头文件（`include/*.h`）和库文件（`lib/libmqttclient.so`）拷贝到自己工程中，比如：

```makefile
.
├── include
│   ├── common
│   ├── mbedtls
│   ├── mqtt
│   ├── mqttclient
│   ├── network
│   ├── platform
│   └── test
├── lib
│   └── libmqttclient.so
├── main.c
├── Makefile
└── mqtt_test
```

​		然后，编写 Makefile 或 cmake，进行编译。以 Makefile 为例：

```makefile
all:
	arm-linux-gnueabihf-gcc main.c -o mqtt_test -I ./include/test/ -I ./include/common/ -I ./include/mqttclient -I ./include -I ./include/common/log -I ./include/mqtt/ -I ./include/platform/linux/ -I ./include/network/ -L ./lib -lmqttclient -lpthread

.PHONY:clean
clean:
	rm mqtt_test -rf
```

​		**<font color='red'>需要注意的是，需要将用到的动态库文件 `libmqttclient.so` 拷贝到开发板的 `/lib` 或者 `/usr/lib` 路径下。</font>**最后，就可以在开发板执行交叉编译好的可执行文件了。



## 五、腾讯物联网云平台的使用

[腾讯云物联网服务器与微信小程序设计](https://blog.csdn.net/xiaolong1126626497/article/details/134759828)







