# Cortex-M4 移植边界

根目录运行 `bash port/build.sh`。用 Arm GNU 工具链、ST HAL、CMSIS 和 FreeRTOS 头文件编译并部分链接为可重定位对象。最后的 nm 清单列出仍须由 Cube 工程提供的符号。不能直接烧录此对象。

| 任务 | 约定 |
| --- | --- |
| sample | 已初始化且已校准的 AHT20，I²C1。每 2 s 采样，两个长度为 1 的队列分别给显示和串口 |
| screen | 提供 display_reading 回调。示例为 SPI1 接口预留，I²C 版 SSD1306 需要替换该回调并管理总线互斥 |
| rtu | UART2，9600 8E1，128 字节循环 RX DMA，发送时通过 rs485_drive 禁止回显并切换方向。Nucleo 板载虚拟串口可能共用 UART2，使用前需核对跳线 |
| watch | 每 3.5 s 比较三个任务心跳，全部前进才喂狗。IWDG 需留出启动和时钟误差裕量 |

使用 1 kHz RTOS 节拍，HAL 时基独立。调用 monitor_start 成功后才启动调度器。需实测栈余量、DMA 调度间隔、DE 方向翻转及回显。假设主机两次查询留出至少 10 ms 静默且先等待回复。5 ms 软件静默检测不适用于满速连续帧。任务心跳不证明传感器读数有效。
