# STM32F401 · 环境监测

[![Sensor tests](https://github.com/kgkjkjkk/stm32f401-env-monitor/actions/workflows/test.yml/badge.svg)](https://github.com/kgkjkjkk/stm32f401-env-monitor/actions/workflows/test.yml)

A portable AHT20 sampling module for the NUCLEO-F401RE, with a simulated I²C bus and a blocking STM32 HAL adapter.

## 拔掉传感器时，屏幕该显示什么？

每次采样都生成新的序号和状态。只有 `status == OK` 时温湿度字段才有效。上层应在失败时显示错误或短横线，避免把旧值或零值当作当前读数。下一次采样成功后才恢复显示。

| 文件 | 设计要点 |
| --- | --- |
| [monitor.h](monitor.h) | 读数结构与总线回调，可替换为模拟设备 |
| [monitor.c](monitor.c) | 有界重试、CRC-8、校准状态检查、定点换算 |
| [stm32_port.c](stm32_port.c) | HAL I²C 收发与超时，依赖外部 Cube 工程 |
| [test.c](test.c) | 正常读数、发送失败、接收失败、持续忙、延迟就绪、坏帧和恢复 |

## 工业通信与调度

[任务实现](port/tasks.c) · [移植要求](port/README.md) · [Modbus 实现](industrial.c) · [上位机](poll.py) · [ARM 编译及单元测试](https://github.com/kgkjkjkk/stm32f401-env-monitor/actions/runs/52024380349)

```mermaid
flowchart TD
    A["AHT20 / I²C"] --> B["采样任务"]
    B -->|"覆盖队列"| C["SPI 显示回调"]
    B -->|"最新快照"| D["Modbus RTU 任务"]
    E["循环 DMA + 环形缓冲区"] --> D
    D --> F["RS485 接口与 Python 轮询"]
    B -.-> G["心跳监督与 IWDG"]
    C -.-> G
    D -.-> G
```

站号 1，功能码 04。按地址 0–4 依次读取状态、温度、湿度、序号高字和低字。状态 1 表示有效。温度是有符号 16 位数，温湿度放大 100 倍。无效数值字段发送 0x8000 与 0xFFFF。

```sh
gcc -std=c11 -Wall -Wextra -Werror industrial.c test_rtu.c -o rtu
./rtu
python3 poll.py
bash port/build.sh
```

主机测试完成 86,400 次模拟轮询，覆盖错误帧、异常码、缓冲区回绕和无效样本。Arm GNU 编译通过，生成包含采样、HAL 适配、通信和 FreeRTOS 任务的可重定位目标文件。

## 在电脑上复现

```sh
gcc -std=c11 -Wall -Wextra -Werror -pedantic monitor.c test.c -o test_monitor
./test_monitor
```

测试帧 `08 80 00 06 00 00 A6` 应解码为 25.00 °C、50.00 %RH。把第五个字节的最低位翻转后应返回 BAD_CRC。恢复原帧并再次读取时应得到新的有效样本。

## 移植到 NUCLEO-F401RE

1. 在已启用 I²C 和 HAL 时基的 STM32Cube 工程中加入 monitor.h、monitor.c、stm32_port.c。连接和初始化按 [Aosong AHT20 数据手册](https://www.aosong.com/userfiles/files/media/Data%20Sheet%20AHT20.pdf) 执行，调用前确认设备已校准并支持七字节读帧。
2. 在包含 HAL 和 monitor.h 的应用文件中声明 `Reading sample_aht20(I2C_HandleTypeDef *, uint32_t);`，在主循环内调用 `Reading r = sample_aht20(&hi2c1, ++seq);`。seq 为初值 0 的 uint32_t 变量。
3. 仅当结果有效时使用数值，单位分别为 0.01 °C 和 0.01 %RH。该适配器使用阻塞延时，避免在中断中调用。初始等待 85 ms，忙时最多追加三次 10 ms 等待，另计总线收发耗时。

## 验证边界

采集核心已执行 Cortex-M4 目标编译，可用以下命令复现。

```sh
arm-none-eabi-gcc -mcpu=cortex-m4 -mthumb -std=c11 -Wall -Wextra -Werror -Os -c monitor.c
```

目前没有可直接烧录的完整镜像。还需补齐 Cube 外设配置、RS485 方向控制和屏幕回调，在实板测量 DMA 接收间隔与总线波形。持续 24 小时的实物测试仍待执行。见[记录模板](bench.md)。
