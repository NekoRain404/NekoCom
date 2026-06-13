<div align="center">

# 🐱 NekoCom

**Qt Widgets 桌面串口调试助手**

[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](https://www.gnu.org/licenses/gpl-3.0)
[![Qt 5.15](https://img.shields.io/badge/Qt-5.15-green.svg)](https://www.qt.io/)
[![C++17](https://img.shields.io/badge/C++-17-orange.svg)](https://isocpp.org/)

</div>

---

NekoCom 是一款轻量级的串口调试工具，灵感来自 CuteCom，专为嵌入式开发者设计。

## ✨ 功能特性

| 分类 | 功能 |
|------|------|
| **串口连接** | 自动检测串口、手动输入端口、波特率选择、DTR/RTS 控制 |
| **会话管理** | 多会话配置保存、快速切换、实时连接状态 |
| **数据收发** | 文本/HEX 双模式、多种行尾格式、命令历史、快捷键发送 |
| **文件传输** | 分块流式传输、进度显示、队列管理 |
| **终端显示** | 实时渲染、HEX/二进制/结构视图、暂停/跟随滚动 |
| **日志记录** | 定时批量写入、原始 HEX 字节、可见控制字符 |
| **界面主题** | Dark / Light / Soft 三种主题、UI 缩放支持 |

## 🚀 快速开始

### 从源码构建

```bash
# 依赖：Qt 5.15+ (Widgets, SerialPort)
git clone https://github.com/NekoRain404/NekoCom.git
cd NekoCom

cmake -S . -B build
cmake --build build -j$(nproc)
./build/NekoCom
```

### 运行测试

```bash
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```

### 发布版本

```bash
# 生成精简二进制
cmake --build build --target nekocom_stripped
./build/NekoCom.stripped
```

## ⌨️ 快捷键

| 快捷键 | 功能 |
|--------|------|
| `Ctrl+D` | 连接/断开串口 |
| `Ctrl+Enter` | 发送数据 |
| `Ctrl+L` | 清空终端 |
| `Ctrl+F` | 搜索 |
| `Ctrl+P` | 切换发送面板 |
| `Ctrl+Shift+E` | 导出终端 |
| `F5` | 刷新串口列表 |
| `Ctrl+↑/↓` | 命令历史 |

## 📁 项目结构

```
NekoCom/
├── src/
│   ├── app/          # 应用设置、会话持久化、主题
│   ├── core/         # 串口控制、流程逻辑、字节格式化
│   └── ui/           # 窗口、工具栏、面板、对话框
├── tests/            # CTest 单元测试 (24 个)
├── scripts/          # 发布打包脚本
└── docs/             # 架构文档、发布说明
```

## 🏗️ 架构设计

项目遵循**职责分离**原则：

- **`app/`** - 应用层：设置持久化、会话存储、主题样式
- **`core/`** - 核心层：串口控制、业务流程、数据模型，无 UI 依赖
- **`ui/`** - 界面层：窗口组件、用户交互，仅接收 core 层数据

核心模块通过轻量回调与 UI 通信，避免循环依赖。

## 📦 发布内容

从 [Releases](https://github.com/NekoRain404/NekoCom/releases) 下载：

- `NekoCom` - 完整可执行文件
- `NekoCom.stripped` - 精简版（无调试符号）
- `NekoCom-current-linux-x86_64.tar.gz` - Linux 打包

## 📄 许可证

本项目基于 [GPL-3.0](LICENSE) 开源。

---

<div align="center">

**NekoCom** · Built with Qt & C++17

</div>
