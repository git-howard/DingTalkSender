# DingTalk Sender

这是一个轻量级的命令行工具，用于通过钉钉（DingTalk）机器人的 Webhook 发送文本消息。支持 Windows 和 Linux 平台。

## 功能特点

*   **跨平台支持**：提供 Windows (C++) 和 Linux (Shell Script) 两个版本。
*   **配置简单**：使用 `DingTalkSender.ini` 文件管理配置，支持 Webhook URL 和安全关键字。
*   **自动初始化**：首次运行若未检测到配置文件，会自动生成模板。
*   **中文支持**：妥善处理了 Windows 命令行和配置文件的 UTF-8 编码问题，确保中文消息不乱码。
*   **轻量级**：Windows 版本仅依赖原生 WinHTTP API，无第三方库依赖；Linux 版本依赖 `curl` 和系统自带工具。

## Windows 版本

### 编译

确保您的系统已安装 MinGW (g++) 编译器。

运行项目目录下的 `build.bat` 脚本进行编译：

```powershell
.\build.bat
```

编译成功后将生成 `DingTalkSender.exe`。

### 使用

1.  **运行程序**：
    ```powershell
    .\DingTalkSender.exe "这是一条测试消息"
    ```
2.  **首次运行**：
    如果当前目录下没有 `DingTalkSender.ini`，程序会自动创建。请打开该文件并填入您的钉钉机器人 Webhook 地址。

## Linux 版本

### 使用

脚本位于 `DingTalkSender.sh`。

1.  **赋予执行权限**：
    ```bash
    chmod +x DingTalkSender.sh
    ```

2.  **运行脚本**：
    ```bash
    ./DingTalkSender.sh "这是一条测试消息"
    ```

3.  **配置**：
    脚本同样读取当前目录下的 `DingTalkSender.ini`。如果不存在，首次运行会自动创建。

## 配置文件说明

配置文件名为 `DingTalkSender.ini`，格式如下：

```ini
[DingTalk]
; 钉钉机器人的Webhook地址
Webhook=https://oapi.dingtalk.com/robot/send?access_token=YOUR_ACCESS_TOKEN
; 消息中的关键字（如果使用了关键字安全设置）
Keyword=【通知】
```

*   **Webhook**：必填，您的钉钉机器人完整 Webhook URL。
*   **Keyword**：选填，如果机器人设置了“自定义关键字”安全策略，请在此处填入关键字。程序会自动将关键字拼接到消息最前方。

## 作者

*   [git-howard](https://github.com/git-howard/)
