# 幽光深海 · Abyss Deep

**ESP32-S3 桌面鱼缸**　·　240 × 240　·　微雪 1.54 英寸触摸屏　·　`1.2.3-abyss.12`

幽蓝蝠鲼在海洋雪中滑翔，水母随伞盖收缩缓缓上浮。星尘鲸偶尔穿过画面，尾鳍卷起一小片发亮的水流。

![幽光深海网页控制台预览，画面含青蓝色蝠鲼和紫色水母](docs/images/dashboard.png)

[手机布局](docs/images/mobile.png) · [浮游图鉴](docs/images/gallery.png) · [固件界面](docs/images/screens.png) · [实测数据](docs/fps.csv) · [来源与发布说明](NOTICE.md)

## 先看效果

下载仓库并解压，用浏览器打开 [docs/index.html](docs/index.html)。右上角可切换手机视图，点击「无尽深海」切换深海花园，选择「召唤鲸鱼」观察巨鲸过境。

网页演示直接在浏览器里运行，交互和设备数据为本地模拟。控制页的天气、时间和电量使用固件样张。网页无需联网，不向开发板发送命令。**实机操作请打开鱼缸本身的地址。**

| 版本 | 可以体验的内容 |
| --- | --- |
| 实体鱼缸 | 无尽深海、深海花园、六种常驻生物、星尘鲸与尾流。最多常驻 5 只，鲸鱼单独过境 |
| 板载信息页 | 生物状态、昼夜天气、走秒时钟和电量水球。直接切页，鱼缸主画面无文字 |
| 板载控制台与离线预览 | 动态生物、投喂、搅水、换水、放生、图鉴与设置交互 |
| Mac 测试程序 | 用固件绘图代码渲染固定场景，检查所有页面组合和控件 |

![状态、天气、时钟与电量样张](docs/images/screens.png)

上图由电脑运行移植后的绘图代码生成。样例数据固定，实际屏幕和分光棱镜的亮度、色彩可能不同。

## 在手机上控制鱼缸

手机与鱼缸接入同一局域网后，打开 [cybertank.local](http://cybertank.local/)。域名响应慢或无法解析时，直接用浏览器打开路由器设备列表或鱼缸串口状态显示的 IP 地址，使用 HTTP。尚未配网时连接 CyberTank-XXXX 热点，打开 [192.168.4.1](http://192.168.4.1/)，在「网络」页设置 2.4 GHz Wi-Fi 和城市，热点模式下也保留了简易入口 [/setup](http://192.168.4.1/setup)。保存配网会重启设备。仅在可信网络内使用，勿将接口映射到公网。

打开「系统」可核对固件版本。手机用本地画布呈现鱼缸，生物、饱食度、环境、屏幕页面和电量从设备同步。游姿、坐标与过境时刻可能和小屏略有差别。点「浮游图鉴」浏览介绍，点「在设备上查看图鉴」才会切换小屏。放生按物种和数量执行。控制台在前台约每 2.4 秒读取状态，后台暂停轮询，滑条停下 230 ms 后提交。板载页面为单个 gzip 文件，无需外部资源。

[本次控制台实测](docs/controller.md) · [逐窗口数据](docs/controller.csv)

## 准备固件源码

本仓库基于 [Ithelian/CyberAquarium 的固定提交](https://github.com/Ithelian/CyberAquarium/tree/402ffb4a74142c388a68a0ac49b05eaf06366f3a)，保存新增文件和增量修改。使用 Python 3.9 或更高版本及 Git，在仓库根目录运行

```bash
python3 tools/prepare.py
```

该命令在临时目录获取固定版本，逐文件核对输入和合成结果，生成可直接打开的 `Firmware/` 工程。遇到与本地编辑冲突的文件会停止。已有上游 Git 仓库或对应的原始源码目录时可以离线运行

```bash
python3 tools/prepare.py --upstream /path/to/CyberAquarium
python3 tools/prepare.py --upstream /path/to/CyberAquarium --check
```

Git 仓库会读取指定提交，忽略工作树的未提交改动。使用普通文件夹时直接读取其文件。可用 `--out` 指定新目录，避免覆盖本地开发结果。合成目录被 Git 忽略，包含依赖上游的内容。

### 编译与硬件

实测目标为 [微雪 ESP32-S3-Touch-LCD-1.54](https://docs.waveshare.com/ESP32-S3-Touch-LCD-1.54)，16 MB Flash，8 MB 八线 PSRAM。其他同名芯片的引脚和分区可能不同。编译环境为 PlatformIO Core 6.2.0、pioarduino 55.03.313、Arduino-ESP32 3.3.13，项目已在 `platformio.ini` 中固定板卡与库。首次编译需获取相应依赖。

```bash
pio run -d Firmware
```

写入前核对板型、分区与端口并备份原板。以下命令会改写所连接的开发板。只连接一块目标板时可使用

```bash
pio run -d Firmware -t upload
```

分段地址为启动程序 `0x0000`、分区表 `0x8000`、OTA 初始化数据 `0xF000`、应用 `0x20000`。请勿将单独的应用镜像写在地址 0。串口速率为 115200。建议只在可信局域网运行设备控制台，配网、设备备份和串口日志均应留在本地。

### 交互

| 操作 | 效果 |
| --- | --- |
| 左右滑动或短按 MINUS | 循环切换五个页面 |
| 鱼缸内快速上划或下划 | 切换环境或召唤星尘鲸 |
| 鱼缸内双击或短按 PLUS | 定点投喂或撒食 |
| 状态页点生物左右两侧 | 查看不同常驻生物 |
| 电量页拖动底部滑块 | 调节音量 |
| 长按 PLUS | 切换画面方向以适配棱镜 |

## 测试与复现

在安装 Xcode 命令行工具的 Mac 上，先准备好固件源码，再执行

```bash
bash Firmware/mac/test.sh
bash Firmware/mac/stress.sh
Firmware/build-preview/Preview
```

板载页面由共享的美术、布局与组件加上 `WebConsole/device.js` 生成。工程已包含压缩数据。修改网页后在仓库根目录执行以下命令，再重新编译固件。发布改动时同步更新 overlay 和清单，详见 NOTICE。

```bash
python3 WebConsole/device_build.py
python3 WebConsole/device_build.py --check
```

离线演示网页源码位于 `WebConsole/`，修改后执行 `python3 WebConsole/build.py` 重新生成单文件页面。执行 `python3 WebConsole/build.py --check` 检查生成物是否同步。可选的浏览器测试使用 macOS、Google Chrome 和 Node.js 24，在仓库根目录执行 `node WebConsole/test.mjs all`，截图和临时浏览器数据位于被忽略的 `build/browser/`。

### 上一版五页数据

| 实测场景 | 送屏 FPS | 平均绘制耗时 |
| --- | ---: | ---: |
| 无尽深海，两只常驻 | 30.30 | 4.47 ms |
| 生物状态 | 30.30 | 10.80 ms |
| 多云夜景与海浪 | 30.30 | 25.97 ms |
| 走秒与水母 | 30.30 | 15.72 ms |
| 电量水球 | 30.31 | 28.60 ms |

上表为 1.2.3-abyss.11 在目标板上的历史实测。每项取两个连续约 5 秒的窗口，按 SPI 写入完成时间统计，排除启动与切换。天气和时钟的完整动画由临时数据驱动，未覆盖联网请求时的额外负载。详情见 [CSV](docs/fps.csv)。

## 工程目录

| 目录 | 内容 |
| --- | --- |
| `overlay/src/core/` | 深海生物、场景、信息页、文字渲染和预生成 UI 图块 |
| `overlay/src/board/` | LCD 分块传输与板载页面压缩数据 |
| `overlay/mac/`、`overlay/tools/` | Mac 测试及界面资源生成工具 |
| `changes/` | 在上游文件上应用的行级改动 |
| `tools/` | 固定版本、校验清单、组装脚本 |
| `WebConsole/`、`docs/` | 新网页的可编辑源码、独立演示、样张和帧率数据 |

来源、再分发边界与生成文件说明见 [NOTICE.md](NOTICE.md)。
