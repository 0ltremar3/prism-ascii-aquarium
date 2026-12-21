# Prism ASCII Aquarium · 棱镜鱼缸

ESP32-S3 + 240×240 ST7789 + 30 mm beamsplitter cube.

这是 [POWER-PILL / ASCII-Aquarium](https://github.com/POWER-PILL/ASCII-Aquarium) 的独立硬件适配。沿用 [v2.39 原版动画](https://github.com/POWER-PILL/ASCII-Aquarium/blob/ea7d01b33e04c1af5149996f84414aa44f9c0e38/ASCII_Aquarium_CYD/ASCII_Aquarium_CYD_2.39.ino)，使用方形画布和黑色背景。上电自动播放，首次启动方向采用这次棱镜实装的校准值。

## 器材

- ESP32-S3 开发板（烧录与 SPI 刷新验证使用 16 MB Flash 配置）
- 1.54 英寸 ST7789 SPI 屏幕，240×240
- 30×30×30 mm 分光棱镜
- 杜邦线和 USB 数据线

## 接线

| ST7789 | ESP32-S3 |
| --- | --- |
| GND | GND |
| VCC | 3V3 |
| SCL | GPIO 21 |
| SDA | GPIO 47 |
| RES | GPIO 45 |
| DC | GPIO 40 |
| CS | GPIO 41 |
| BLK | GPIO 42（默认高电平点亮） |

GPIO 45 是 ESP32-S3 的启动绑带引脚。当前这块板实测 Flash 电压由 eFuse 固定为 3.3 V。给另一块板烧录前，请按其模块规格核对 GPIO 45 的启动配置。

## 构建与烧录

安装 [PlatformIO Core](https://docs.platformio.org/en/latest/core/installation/index.html)，然后运行以下命令。首次构建会从上游仓库下载固定版本的动画源码。把示例端口替换为 `pio device list` 列出的板子端口，例如 Windows 的 `COM5`。

```sh
git clone https://github.com/0ltremar3/prism-ascii-aquarium.git
cd prism-ascii-aquarium
pio device list
pio run -t upload --upload-port /dev/cu.usbmodem14401
pio device monitor -p /dev/cu.usbmodem14401
```

## 对准棱镜

1. 屏幕朝上，将 30×30×30 mm 棱镜居中对准液晶的有效显示区。从相邻的侧面看棱镜，找到能看到屏幕反射的那一侧。
2. 打开 115200 波特率的串口终端，发送 `t`。校准图的白框应四边完整，`TOP` 在上方，`L` 在左侧，`R` 在右侧，底部色块顺序是红、绿、蓝。
3. 从棱镜看校准图时，先用 `r` 调正上下方向，再用 `m` 纠正左右镜像。看到字样正立后，再发一次 `t` 回到鱼缸。

| 串口字符 | 功能 |
| --- | --- |
| `r` | 切换到下一个 90° 方向 |
| `m` | 沿鱼缸的左右方向翻转，水草仍处在画面的同一侧 |
| `t` | 切换校准图和鱼缸 |
| `?` | 查看当前配置和已发送的帧数 |
| `p` / `d` | 开启 / 关闭面板坐标的横向镜像 |
| `y` | 白框缺边时，在行偏移 80 和 0 之间切换 |
| `i` | 黑底和亮部反相时，切换面板颜色反转 |
| `c` | 红蓝互换时，切换 RGB / BGR |

镜像、旋转与面板设置会在断电后保留。校准图只在当次运行中生效。

## 许可

[MIT 许可](LICENSE)适用于此仓库的适配代码与文档。原版动画由 POWER-PILL 提供，构建时直接从上游获取。
