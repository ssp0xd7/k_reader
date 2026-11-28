# k_reader

M5Stack StopWatch C152 上的离线英语跟读工具。内置 10 个日常句子和 10 个常用单词，可以听示范、录音和回听。USB 一次烧录即可使用。

## 硬件与按键

C152 配备 ESP32-S3R8、16 MB Flash、8 MB OPI PSRAM、1.75 英寸圆形 AMOLED（可见 466 × 466，CO5300 QSPI）、CST820B 触摸、ES8311 音频编解码器、MEMS 麦克风、AW8737A 功放、扬声器和振动马达。屏幕驱动提供 468 × 468 的坐标区域，固件用 PSRAM 中的 RGB565 画布整帧绘制，并按圆形可见区换行。[M5Stack 产品文档](https://docs.m5stack.com/en/core/StopWatch) · [参考项目的屏幕实测](https://github.com/jacobe603/m5stack-stopwatch-reference/blob/9e16eb99acccb96ce1af0edf6bfcaef849413e85/display-api.md)

面向屏幕时，左侧拇指键是 **`M5.BtnA`（GPIO 2，KEYA，黄色）**，右侧食指键是 **`M5.BtnB`（GPIO 1，KEYB，蓝色）**。映射集中在 `src/config.h`。[参考项目的按键实测](https://github.com/jacobe603/m5stack-stopwatch-reference/blob/9e16eb99acccb96ce1af0edf6bfcaef849413e85/shot-counter.md#core-interaction)

固件在录音前关闭扬声器，在播放前关闭麦克风。振动由 `M5.Power.setVibration()` 控制。[官方麦克风示例](https://docs.m5stack.com/en/arduino/stopwatch/mic) · [参考项目的振动实测](https://github.com/jacobe603/m5stack-stopwatch-reference/blob/9e16eb99acccb96ce1af0edf6bfcaef849413e85/power-management.md#vibration-motor)

## 使用方法

开机显示操作说明 5 秒，随后恢复上次浏览的条目。

| 操作 | 功能 |
| --- | --- |
| 单击左键 | 播放示范，再按一次停止 |
| 长按右键约 0.4 秒 | 振动提示后录音，松开或满 15 秒结束，结束时再次振动 |
| 单击右键 | 回听当前条目的录音 |
| 点击屏幕 | 展开或关闭释义 |
| 左滑或右滑 | 切换到下一条或上一条，首尾循环 |
| 从顶部向下滑 | 打开亮度和音量滑块，拖动即时生效，上滑或 3 秒无触摸后关闭 |

换条目或重启会清除录音。浏览位置、亮度和音量保存在 NVS 中。录音期间，页面切换和播放操作暂停。

## 在 macOS 构建和烧录

1. 安装 VS Code 和 **PlatformIO IDE** 扩展，打开项目目录后使用扩展的终端。也可以安装命令行版，任选 `brew install platformio` 或 `pipx install platformio`。
2. 将拿到的仓库克隆到本地并进入项目目录。首次构建会下载工具链和库。

   ```sh
   git clone <仓库地址> k_reader
   cd k_reader
   pio run
   ```

3. 用支持数据传输的 USB-C 线连接 StopWatch。运行 `pio device list`，或在连接前后比较 `ls /dev/cu.*` 的输出，确认新出现的端口，例如 `/dev/cu.usbmodem1101`。
4. 执行 `pio run -t upload`。如果有多个设备，用 `pio run -t upload --upload-port /dev/cu.usbmodem1101` 指定实际端口。
5. 如果无法连接，先退出占用端口的串口监视器。保持 USB-C 数据线已连接，按住**电源键**约 2 秒，看到绿灯闪烁后松开。重新查找端口并上传。若上传后仍处于下载模式，短按电源键启动固件。[官方产品文档](https://docs.m5stack.com/en/core/StopWatch#enter-download-mode) · [官方 Arduino 快速开始](https://docs.m5stack.com/en/arduino/stopwatch/program)

构建固定使用 pioarduino 55.03.37（Arduino-ESP32 3.3.7）及 M5Unified、M5GFX 0.3.0。通用 ESP32-S3 板配置覆盖为 16 MB Flash 和 QIO/OPI 内存模式，M5GFX 在启动时探测具体设备。8 MiB 应用分区包含代码、教材和字体，上传时无需另行写入文件系统。[pioarduino 发布版本](https://github.com/pioarduino/platform-espressif32/releases/tag/55.03.37) · [M5GFX 探测源码](https://github.com/m5stack/M5GFX/blob/0.3.0/src/board_detect/m5/esp32s3.inl)

## 添加或更新教材

1. 编辑 `content/content.json`。句子填写 `en`、`zh`、`note`。单词填写 `en`、`phonetic`、`pos`、`zh`、`example`、`example_zh`。短句和短释义更适合圆屏。
2. 安装 Python 依赖、FFmpeg 和 DejaVu Sans 字体。字体只用于生成 IPA 子集，中文使用 M5GFX 的 efontCN 字体。[DejaVu Fonts](https://dejavu-fonts.github.io/)

   ```sh
   python3 -m venv .venv
   source .venv/bin/activate
   pip install edge-tts Pillow
   brew install ffmpeg
   python3 tools/gen_content.py --ipa-font /path/to/DejaVuSans.ttf
   pio run -t upload
   ```

   若系统能按文件名找到字体，可直接运行 `python3 tools/gen_content.py`。将生成的 `src/content_data.cpp`、`src/content_data.h` 和 `src/ipa_font.cpp` 一并纳入版本控制。

生成脚本联网调用 Edge TTS 的美式 Aria 神经语音，语速降低 10%。FFmpeg 裁去首尾静音、统一响度并输出 16 kHz 单声道有符号 16 位 PCM。单词音频先读单词，再停顿约 350 ms，随后读例句。教材生成需要联网，设备使用时完全离线。

## 已知限制

- 已在 PlatformIO 下编译。尚未在真实 StopWatch 上烧录验证音频、触摸、振动及显示效果。
- 每条仅保留最近一次录音。录音从起始振动后开始，ES8311 启动后可能还有短暂预热静音。松开时仅保留已完成的 40 ms 采样块。
- 释义卡按短教材排版。过长的自定义文本会显示省略号，新增生僻字需确认 efontCN 有对应字形。
