# SingASong

基于 STM32F103C8T6 的蜂鸣器乐谱播放器示例。项目使用 STM32 HAL 和定时器 PWM 输出音符，并提供独立的乐谱数据结构与播放接口，便于替换或扩展曲目。

## 功能

- 使用 TIM2_CH2 与 TIM3_CH3 同时输出同一旋律音高。
- 通过 PWM 频率表示音高，通过毫秒延时控制音符时值。
- 支持休止符和可配置音符时值。
- 示例曲目：Gypsy Bard（《吉普赛铃鼓》），25 小节。

> 两路 PWM 输出的是同一个音高，可分别连接两个蜂鸣器或压电发声器；当前不是双声部和弦播放器。

## 硬件

| 项目 | 说明 |
|---|---|
| MCU | STM32F103C8T6（Blue Pill 或兼容板） |
| 发声器 | 两个无源蜂鸣器或压电片，建议各自串联约 100–330 Ω 电阻 |
| PWM 输出 1 | PA1：TIM2_CH2 |
| PWM 输出 2 | PB0：TIM3_CH3 |
| 下载/调试 | ST-Link 或兼容 SWD 调试器 |
| 供电 | 与开发板规格相符的稳定 3.3 V 供电 |

每个发声器接在对应 PWM 引脚与 GND 之间。不要将大功率扬声器直接接到 MCU 引脚。有源蜂鸣器通常不能按 PWM 频率正确演奏音高。

工程当前运行时钟为 HSI 8 MHz，播放器也按 8 MHz 定时器时钟计算。修改系统时钟、APB 分频或定时器预分频时，请同步调整播放器中的时钟常量。

## 软件环境

- STM32CubeIDE
- STM32CubeF1 HAL（工程内含 CMSIS 与 HAL 驱动）
- ARM GNU 工具链（由 STM32CubeIDE 管理）

## 构建与运行

1. 在 STM32CubeIDE 中选择 **File → Open Projects from File System**，导入本目录工程。
2. 确认目标器件为 STM32F103C8T6，PWM 配置为 PA1 / TIM2_CH2 和 PB0 / TIM3_CH3。
3. 选择 **Project → Build Project** 构建工程。
4. 连接 ST-Link，下载并运行程序。
5. 复位后，`main()` 初始化 HAL、时钟和定时器，并调用 `BuzzerPlayer_Play()` 播放曲目。播放结束后程序停留在主循环。

更换默认曲目时，在 `main.c` 中将 `GypsyBard_Score` 和 `GypsyBard_ScoreLength` 换成自己的乐谱数组和长度。

## 播放器接口

接口声明位于 `Core/Inc/BuzzerPlayer.h`，实现位于 `Core/Src/BuzzerPlayer.c`。

```c
void BuzzerPlayer_Play(TIM_HandleTypeDef *timer_a, uint32_t channel_a,
                       TIM_HandleTypeDef *timer_b, uint32_t channel_b,
                       const GypsyNote *score, uint16_t note_count);

void BuzzerPlayer_Stop(TIM_HandleTypeDef *timer_a, uint32_t channel_a,
                       TIM_HandleTypeDef *timer_b, uint32_t channel_b);
```

工程中的调用示例：

```c
BuzzerPlayer_Play(&htim2, TIM_CHANNEL_2,
                  &htim3, TIM_CHANNEL_3,
                  GypsyBard_Score, GypsyBard_ScoreLength);
```

- `timer_a` / `timer_b`：已经初始化为 PWM 模式的定时器句柄。
- `channel_a` / `channel_b`：对应 PWM 通道。
- `score`：`GypsyNote` 数组。
- `note_count`：数组元素数量。
- `BuzzerPlayer_Stop()`：将比较值设为 0 并停止两个 PWM 通道。

`BuzzerPlayer_Play()` 是阻塞式函数：逐项播放，使用 `HAL_Delay()` 等待每个音符结束，整段乐谱完成后才返回。频率为 0 时输出静音。

## 乐谱数据格式

类型定义在 `Core/Inc/GypsyBard.h`：

```c
typedef struct
{
  uint16_t frequency_hz;   /* 音高频率，单位 Hz；0 表示休止 */
  uint8_t duration_units;  /* 时值单位 */
  uint8_t tie_to_next;     /* 延音标记 */
} GypsyNote;
```

节拍常量当前设置为四分音符 120 BPM：

```c
#define GYPSY_BPM           120u
#define GYPSY_SIXTEENTH_MS  (60000u / (GYPSY_BPM * 4u))
```

一个 `duration_units` 等于一个十六分音符时值。当前速度下每单位为 125 ms：

| 时值 | `duration_units` | 持续时间 |
|---|---:|---:|
| 十六分音符 | 1 | 125 ms |
| 八分音符 | 2 | 250 ms |
| 附点八分音符 | 3 | 375 ms |
| 四分音符 | 4 | 500 ms |
| 附点四分音符 | 6 | 750 ms |
| 二分音符 | 8 | 1000 ms |

**关于延音：** `tie_to_next` 字段目前只是乐谱元数据，播放器并没有据此改变播放行为；相邻同音符仍按各自数组项处理。若需要真正无缝延音，需要扩展播放器逻辑。

### 自定义乐谱示例

```c
#include "BuzzerPlayer.h"

static const GypsyNote MyScore[] =
{
  { 440u, 2u, 0u }, /* A4，八分音符 */
  {   0u, 2u, 0u }, /* 休止，八分音符 */
  { 523u, 4u, 0u }  /* C5，四分音符 */
};

/* 在对应定时器完成 PWM 初始化后调用 */
BuzzerPlayer_Play(&htim2, TIM_CHANNEL_2,
                  &htim3, TIM_CHANNEL_3,
                  MyScore,
                  (uint16_t)(sizeof(MyScore) / sizeof(MyScore[0])));
```

数组中的每个元素代表依次播放的单声部音符或休止符。创建曲目时，时值应大于 0，并让数组长度与元素数量一致。

### Gypsy Bard 音高枚举

示例曲目使用以 Hz 表示的固定频率（取整）：

| 枚举 | 频率约值 |
|---|---:|
| `GYPSY_C4` | 262 Hz |
| `GYPSY_EB4` | 311 Hz |
| `GYPSY_F4` | 349 Hz |
| `GYPSY_AB4` | 415 Hz |
| `GYPSY_BB4` | 466 Hz |
| `GYPSY_C5` | 523 Hz |
| `GYPSY_DB5` | 554 Hz |
| `GYPSY_EB5` | 622 Hz |
| `GYPSY_F5` | 698 Hz |
| `GYPSY_G5` | 784 Hz |
| `GYPSY_REST` | 0（休止） |

## 目录结构

```text
Core/
  Inc/
    BuzzerPlayer.h  # 播放器接口
    GypsyBard.h     # 乐谱类型、节拍和音高定义
  Src/
    BuzzerPlayer.c  # PWM 音高与时值播放
    GypsyBard.c     # Gypsy Bard 乐谱数组
    main.c          # 外设初始化与播放入口
Drivers/            # STM32 HAL / CMSIS 驱动
taisie/
  Gypsy_Bard.txt    # 简谱转写说明
  Gypsy_Bard.abc    # ABC 记谱
  Gypsy_Bard.json   # 结构化乐谱数据
```

## 备注

- `taisie/` 中的文本、ABC 和 JSON 是乐谱源资料；固件实际播放的数据是编译进程序的 `GypsyBard_Score[]`。
- 工程构建输出位于 `Debug/`，通常不需要作为源码提交到 GitHub，可按需加入 Git 忽略规则。
- 当前播放器使用阻塞延时，播放期间不会返回主循环处理其他任务。
