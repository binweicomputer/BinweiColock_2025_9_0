# CLAUDE.md

此文件为Claude Code (claude.ai/code)在处理此代码库时提供指导。

## 项目概述

AWTRIX 3是一个开源的自定义固件，适用于Ulanzi智能像素时钟TC001，也可作为旧AWTRIX 2主板的升级版本，甚至适用于自制的矩阵时钟。它设计用于ESP32微控制器。

该固件旨在作为智能家居系统（如HomeAssistant、IOBroker、FHEM、NodeRed等）的伴侣。它通过应用程序（页面）循环显示信息，可以显示时间、日期、温度、湿度，以及通过MQTT或HTTP从外部系统发送的自定义应用程序。

## 高级架构

代码库采用模块化架构，包含几个关键管理器：

1. **DisplayManager** - 处理所有显示相关功能，包括绘制文本、图标、图形、管理应用程序和过渡效果
2. **MQTTManager** - 管理MQTT连接和消息处理
3. **ServerManager** - 处理HTTP服务器功能和Web界面
4. **PeripheryManager** - 管理外围设备，如按钮、蜂鸣器、DFPlayer、传感器
5. **GameManager** - 管理内置游戏，如老虎机和Awtrix Says
6. **UpdateManager** - 处理固件更新
7. **PowerManager** - 管理电源相关功能
8. **MenuManager** - 处理屏幕菜单系统

`main.cpp`中的主循环调用这些管理器的tick()方法来处理各自的功能。

## 关键目录和文件

- `src/` - 主源代码
- `lib/` - 外部库
- `docs/` - 文档
- `Helper_Scripts/` - 用于各种辅助功能的Python/Go脚本
- `platformio.ini` - PlatformIO构建配置

## 常用开发命令

### 构建和刷写
```bash
# 使用PlatformIO CLI
pio run -e ulanzi                    # 为Ulanzi硬件构建
pio run -e awtrix2_upgrade          # 为AWTRIX 2升级构建
pio run -e ulanzi -t upload         # 构建并刷写到Ulanzi
pio run -e ulanzi -t monitor         # 打开串行监视器
```

### 开发工作流程
1. 在`src/`目录中修改代码
2. 使用`pio run -e ulanzi`构建
3. 使用`pio run -e ulanzi -t upload`刷写
4. 使用`pio run -e ulanzi -t monitor`监视串行输出

## API概述

AWTRIX 3提供MQTT和HTTP API进行交互：

- **自定义应用程序/通知**: 发送JSON负载以显示自定义内容
- **设置**: 更改显示设置，如亮度、颜色、时间格式
- **电源控制**: 打开/关闭显示或使设备进入睡眠状态
- **声音**: 播放RTTTL旋律或MP3文件
- **氛围灯**: 将整个矩阵设置为特定颜色
- **指示器**: 在屏幕角落显示小彩色指示器

详细的API文档在`docs/api.md`中。

## 硬件

固件支持Ulanzi TC001时钟，引脚分配如下：
- GPIO32: 矩阵显示
- GPIO26: 左按钮
- GPIO27: 中间按钮
- GPIO14: 右按钮
- GPIO15: 蜂鸣器
- - GPIO35: 光敏电阻(LDR)传感器（可选）
- GPIO21/GPIO22: 温湿度传感器的I2C接口
- GPIO23/GPIO18: DFPlayer的UART接口

支持的传感器包括BME280、BMP280、HTU21DF和SHT31（不包括电池传感器）。

## 自定义应用程序

自定义应用程序是显示动态内容的主要方式。它们可以显示：
- 带有各种格式选项的文本
- 图标
- 条形图和折线图
- 进度条
- 用于自定义图形的绘制命令
- 动画GIF

自定义应用程序可以通过MQTT发送到`[PREFIX]/custom/[appname]`或通过HTTP POST发送到`/api/custom?name=[appname]`。