# OTA 智能家庭环境监测系统

基于 STM32F407 的智能物联网终端，集成多传感器采集、LVGL 触摸交互、OneNET 云平台数据上传、HTTP 天气/校时，以及 **Bootloader + APP 双分区 Wi-Fi OTA 远程固件升级**。

## 🛠 技术栈

- **MCU**：STM32F407（HAL 库）
- **RTOS**：FreeRTOS（任务/事件组/消息队列）
- **GUI**：LVGL（多页面触摸交互）
- **通信**：ESP8266（Wi-Fi，AT 指令）、MQTT、HTTP
- **OTA**：Bootloader、IWDG 独立看门狗、Flash 双分区
- **传感器**：DHT11（温湿度）、KY018（光强）、KY039（心率）
- **平台**：OneNET（MQTT 数据上传 + HTTP 天气/校时）

## 📷 演示效果（待补充）

> 把截图/动图放到仓库的 `docs/` 或 `images/` 目录，然后把下面链接替换掉。

- **LVGL 数据展示页面**：`![数据页](待补充)`
- **LVGL 参数设置 / RTC 时钟页面**：`![设置页](待补充)`
- **OTA 升级过程（Bootloader 串口日志/进度）**：`![OTA](待补充)`

## ✨ 功能特性

- [x] FreeRTOS 多任务调度：LVGL 页面、传感器采集、Wi-Fi/MQTT 通信、RTC 时钟、IWDG 系统监控
- [x] DHT11 / KY018 / KY039 传感器采集，LVGL 页面实时显示
- [x] ESP8266 多连接模式：MQTT 上传数据 + HTTP 请求天气/温湿度/网络时间
- [x] cJSON 解析 OneNET 下发的 JSON 数据
- [x] 独立看门狗 IWDG + 事件组/消息队列，保证任务间通信与异常恢复
- [x] APP/Bootloader 双分区 OTA：Wi-Fi 下载固件 → 参数区记录 `tid/size/md5` → 重启 → Bootloader 校验并刷写 APP 区 → 跳转执行

## 🧠 Flash 分区设计

> 下表地址/大小为示例，请按你工程实际 `STM32F407xx_FLASH.ld` / `.sct` 修改。

| 区域 | 起始地址 | 大小 | 说明 |
|---|---|---|---|
| Bootloader | `0x08000000` | 48 KB | 上电校验参数区，决定跳转 APP 或进入升级 |
| 参数区 | `0x0800C000` | 16 KB | 存储升级标志、`tid`、固件大小、`md5` 等 |
| APP | `0x08010000` | 剩余空间 | 业务应用，启动时重定向 `SCB->VTOR` |

## 📁 仓库目录（待补充）

> 根据你仓库实际结构填写，例如：

## 🚀 编译与烧录

1. **Bootloader**：Keil MDK 打开 Bootloader 工程，编译并烧录到 `0x08000000`。
2. **APP**：打开 `APP_Project` 工程，确认分散加载文件中的 APP 起始地址与分区表一致，编译生成 `.bin`。
3. **OTA 测试**：将 APP 固件 `.bin` 上传到 OneNET（或你的 OTA 服务器），设备通过 Wi-Fi 下载 → 参数区写入 `md5/size/tid` → 重启 → Bootloader 校验并刷写。

## ⚠️ 难点与解决

- **FreeRTOS 任务栈溢出**：通过 `uxTaskGetStackHighWaterMark()` 监测各任务历史最小剩余栈空间，调整任务栈大小，消除偶发死机。
- **多任务总线资源竞争 / LVGL 刷新异常**：使用**事件组**协调多个任务对共享资源的访问，修复页面刷新错乱。
- **RTC 时间异常**：优化 RTC 读写流程，并在 Wi-Fi 连接后通过 HTTP/SNTP 完成网络校时。
- **OTA 固件完整性**：参数区记录 `md5` 与固件大小，Bootloader 刷写前校验，失败则不跳转 APP，保持停留在 Bootloader 等待重新升级。

## 📄 License

仅用于学习与交流。
