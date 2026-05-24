# Local Proxy Server

本地代理服务器 - 支持 SOCKS5 和 HTTP 代理协议

## 功能特性

- **双协议支持**: SOCKS5 代理和 HTTP 代理
- **用户认证**: 用户名/密码验证（支持 Basic 认证）
- **访问控制**: 黑白名单（IP/域名过滤）
- **流量管理**: 实时流量统计与限速功能
- **日志记录**: 详细的日志记录系统
- **图形界面**: Win32 GUI 界面，实时显示连接列表和流量图表

## 编译方法

### 方法一: 使用 CMake (推荐)

```bash
mkdir build
cd build
cmake .. -G "Visual Studio 17 2022" -A Win32
cmake --build . --config Release
```

### 方法二: 使用批处理脚本

直接双击运行 `build.bat`

## 使用说明

### 启动代理

1. 运行 `LocalProxy.exe`
2. 在 "Config" 标签页配置代理参数：
   - SOCKS5 端口（默认 1080）
   - HTTP 端口（默认 8080）
   - 用户认证（用户名/密码）
   - 黑白名单过滤
   - 流量限速
3. 点击 "Start Proxy" 按钮启动

### 浏览器配置

- **SOCKS5 代理**: 浏览器设置 SOCKS5 代理为 `127.0.0.1:1080`
- **HTTP 代理**: 浏览器设置 HTTP 代理为 `127.0.0.1:8080`

## 界面说明

### Connections 标签页
- 显示当前所有活动连接
- 包括连接 ID、类型、客户端 IP、目标地址、上传/下载流量

### Traffic 标签页
- 实时流量图表（上传/下载速度曲线）
- 显示当前速度和总流量统计

### Config 标签页
- 端口配置
- 用户认证设置
- 黑白名单管理
- 流量限制设置

### Logs 标签页
- 实时日志显示
- 记录连接、认证、过滤等事件

## 技术栈

- C++ 17
- Win32 API
- WinSock2
- 多线程编程

## 项目结构

```
localproxy/
├── include/          # 头文件
│   ├── common.h      # 公共定义
│   ├── logger.h      # 日志系统
│   ├── auth.h        # 用户认证
│   ├── filter.h      # 黑白名单过滤
│   ├── traffic.h     # 流量统计
│   ├── socks5.h      # SOCKS5 协议
│   ├── httpproxy.h   # HTTP 代理
│   ├── proxy_server.h # 服务器核心
│   └── gui.h         # GUI 界面
├── src/              # 源文件
│   ├── main.cpp      # 程序入口
│   ├── common.cpp    # 全局变量
│   ├── logger.cpp    # 日志实现
│   ├── auth.cpp      # 认证实现
│   ├── filter.cpp    # 过滤实现
│   ├── traffic.cpp   # 流量实现
│   ├── socks5.cpp    # SOCKS5 实现
│   ├── httpproxy.cpp # HTTP 实现
│   ├── proxy_server.cpp # 服务器实现
│   └── gui.cpp       # GUI 实现
├── CMakeLists.txt    # CMake 配置
└── build.bat         # 编译脚本
```
