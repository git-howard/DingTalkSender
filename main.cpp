#include <windows.h>
#include <winhttp.h>
#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <map>
#include <io.h>

#pragma comment(lib, "winhttp.lib")

// 转换宽字符到UTF-8
std::string ToUtf8(const std::wstring& wstr) {
    if (wstr.empty()) return "";
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), NULL, 0, NULL, NULL);
    std::string strTo(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), &strTo[0], size_needed, NULL, NULL);
    return strTo;
}

// 转换UTF-8到宽字符
std::wstring FromUtf8(const std::string& str) {
    if (str.empty()) return L"";
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
    std::wstring wstrTo(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstrTo[0], size_needed);
    return wstrTo;
}

// JSON字符串转义
std::string EscapeJson(const std::string& s) {
    std::string output;
    for (char c : s) {
        switch (c) {
            case '"': output += "\\\""; break;
            case '\\': output += "\\\\"; break;
            case '\b': output += "\\b"; break;
            case '\f': output += "\\f"; break;
            case '\n': output += "\\n"; break;
            case '\r': output += "\\r"; break;
            case '\t': output += "\\t"; break;
            default: output += c; break;
        }
    }
    return output;
}

// 获取程序所在目录的ini文件路径
std::wstring GetConfigPath() {
    wchar_t buffer[MAX_PATH];
    GetModuleFileNameW(NULL, buffer, MAX_PATH);
    std::wstring path(buffer);
    size_t pos = path.find_last_of(L"\\/");
    // 替换 .exe 扩展名为 .ini，或者直接拼接
    // 这里我们假设配置文件名与程序名一致，或者固定为 DingTalkSender.ini
    // 之前的逻辑是固定为 config.ini，现在改为 DingTalkSender.ini
    return path.substr(0, pos) + L"\\DingTalkSender.ini";
}

// 检查文件是否存在
bool FileExists(const std::wstring& path) {
    return _waccess(path.c_str(), 0) == 0;
}

// 创建配置模板
void CreateConfigTemplate(const std::wstring& path) {
    FILE* fp = _wfopen(path.c_str(), L"w");
    if (fp) {
        fputs("[DingTalk]\n", fp);
        fputs("; 钉钉机器人的Webhook地址\n", fp);
        fputs("Webhook=https://oapi.dingtalk.com/robot/send?access_token=YOUR_ACCESS_TOKEN\n", fp);
        fputs("; 消息中的关键字（如果使用了关键字安全设置）\n", fp);
        fputs("Keyword=\n", fp);
        fclose(fp);
        std::wcout << L"[Info] Config file created at: " << path << std::endl;
        std::wcout << L"[Info] Please update the Webhook URL in DingTalkSender.ini before using." << std::endl;
    } else {
        std::wcerr << L"[Error] Failed to create config file at: " << path << std::endl;
    }
}

// 手动解析INI文件（支持UTF-8）
std::map<std::string, std::string> ReadConfigUtf8(const std::wstring& filePath) {
    std::map<std::string, std::string> config;
    FILE* fp = _wfopen(filePath.c_str(), L"rb"); // 使用二进制模式读取，避免编码转换干扰
    if (!fp) return config;

    char buffer[4096];
    std::string currentSection;
    while (fgets(buffer, sizeof(buffer), fp)) {
        std::string line = buffer;
        
        // 去除首尾空格
        size_t first = line.find_first_not_of(" \t\r\n");
        if (std::string::npos == first) continue;
        size_t last = line.find_last_not_of(" \t\r\n");
        line = line.substr(first, (last - first + 1));

        if (line.empty() || line[0] == ';') continue;

        if (line[0] == '[' && line.back() == ']') {
            currentSection = line.substr(1, line.size() - 2);
        } else {
            size_t delimiterPos = line.find('=');
            if (delimiterPos != std::string::npos) {
                std::string key = line.substr(0, delimiterPos);
                std::string value = line.substr(delimiterPos + 1);
                
                // Trim key and value
                last = key.find_last_not_of(" \t");
                if (last != std::string::npos) key = key.substr(0, last + 1);
                
                first = value.find_first_not_of(" \t");
                if (first != std::string::npos) value = value.substr(first);

                config[currentSection + "." + key] = value;
            }
        }
    }
    fclose(fp);
    return config;
}

bool SendDingTalkMessage(const std::wstring& webhook, const std::wstring& content) {
    if (webhook.empty() || webhook.find(L"YOUR_ACCESS_TOKEN") != std::wstring::npos) {
        std::wcerr << L"Error: Invalid Webhook in DingTalkSender.ini. Please configure it." << std::endl;
        return false;
    }

    // 解析主机名和路径
    URL_COMPONENTS urlComp;
    ZeroMemory(&urlComp, sizeof(urlComp));
    urlComp.dwStructSize = sizeof(urlComp);
    urlComp.dwHostNameLength = (DWORD)-1;
    urlComp.dwUrlPathLength = (DWORD)-1;
    urlComp.dwExtraInfoLength = (DWORD)-1;

    wchar_t* urlBuf = new wchar_t[webhook.length() + 1];
    wcscpy(urlBuf, webhook.c_str());

    if (!WinHttpCrackUrl(urlBuf, (DWORD)wcslen(urlBuf), 0, &urlComp)) {
        std::wcerr << L"Error: Invalid Webhook URL" << std::endl;
        delete[] urlBuf;
        return false;
    }

    std::wstring hostName(urlComp.lpszHostName, urlComp.dwHostNameLength);
    std::wstring urlPath(urlComp.lpszUrlPath, urlComp.dwUrlPathLength);
    if (urlComp.dwExtraInfoLength > 0) {
        urlPath += std::wstring(urlComp.lpszExtraInfo, urlComp.dwExtraInfoLength);
    }

    HINTERNET hSession = WinHttpOpen(L"DingTalkClient/1.0", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!hSession) {
        delete[] urlBuf;
        return false;
    }

    HINTERNET hConnect = WinHttpConnect(hSession, hostName.c_str(), INTERNET_DEFAULT_HTTPS_PORT, 0);
    if (!hConnect) {
        WinHttpCloseHandle(hSession);
        delete[] urlBuf;
        return false;
    }

    HINTERNET hRequest = WinHttpOpenRequest(hConnect, L"POST", urlPath.c_str(), NULL, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE);
    if (!hRequest) {
        WinHttpCloseHandle(hConnect);
        WinHttpCloseHandle(hSession);
        delete[] urlBuf;
        return false;
    }

    // 构建JSON内容
    std::string utf8Content = ToUtf8(content);
    std::string jsonBody = "{\"msgtype\": \"text\", \"text\": {\"content\": \"" + EscapeJson(utf8Content) + "\"}}";

    BOOL bResults = WinHttpSendRequest(hRequest, L"Content-Type: application/json", (DWORD)-1, (LPVOID)jsonBody.c_str(), (DWORD)jsonBody.length(), (DWORD)jsonBody.length(), 0);

    if (bResults) {
        bResults = WinHttpReceiveResponse(hRequest, NULL);
    }

    if (bResults) {
        DWORD dwSize = 0;
        DWORD dwDownloaded = 0;
        LPSTR pszOutBuffer;
        std::string response;

        do {
            dwSize = 0;
            if (!WinHttpQueryDataAvailable(hRequest, &dwSize)) break;
            if (dwSize == 0) break;

            pszOutBuffer = new char[dwSize + 1];
            if (!pszOutBuffer) break;

            ZeroMemory(pszOutBuffer, dwSize + 1);

            if (WinHttpReadData(hRequest, (LPVOID)pszOutBuffer, dwSize, &dwDownloaded)) {
                response += std::string(pszOutBuffer, dwDownloaded);
            }
            delete[] pszOutBuffer;
        } while (dwSize > 0);
        
        // 简单检查返回结果
        if (response.find("\"errcode\":0") != std::string::npos) {
            std::wcout << L"Message sent successfully." << std::endl;
        } else {
            std::cout << "Server Response: " << response << std::endl;
            bResults = FALSE;
        }
    } else {
        std::wcerr << L"Error " << GetLastError() << L" in WinHttpSendRequest." << std::endl;
    }

    WinHttpCloseHandle(hRequest);
    WinHttpCloseHandle(hConnect);
    WinHttpCloseHandle(hSession);
    delete[] urlBuf;

    return bResults == TRUE;
}

int wmain(int argc, wchar_t* argv[]) {
    // 设置控制台输出为UTF-8，防止乱码
    SetConsoleOutputCP(CP_UTF8);

    std::wstring configPath = GetConfigPath();
    bool configCreated = false;

    // 1. 检查配置文件是否存在，不存在则创建
    if (!FileExists(configPath)) {
        CreateConfigTemplate(configPath);
        configCreated = true;
    }

    // 2. 检查参数，如果没有参数则显示帮助
    if (argc < 2) {
        std::wcout << L"Usage: " << argv[0] << L" \"Your message here\"" << std::endl;
        std::wcout << L"\nDescription:" << std::endl;
        std::wcout << L"  Sends a message to a DingTalk robot using the configuration in DingTalkSender.ini." << std::endl;
        std::wcout << L"\nConfiguration:" << std::endl;
        std::wcout << L"  The tool looks for 'DingTalkSender.ini' in the same directory." << std::endl;
        std::wcout << L"  If missing, a template will be created automatically." << std::endl;
        std::wcout << L"\nAuthor:" << std::endl;
        std::wcout << L"  https://github.com/git-howard/" << std::endl;
        return 0;
    }

    // 如果刚刚创建了配置文件，提示用户去修改，不继续发送
    if (configCreated) {
        return 1;
    }
    
    std::wstring message = argv[1];
    
    // 读取配置
    auto config = ReadConfigUtf8(configPath);
    
    std::string webhookUtf8 = config["DingTalk.Webhook"];
    std::string keywordUtf8 = config["DingTalk.Keyword"];

    std::wstring webhook = FromUtf8(webhookUtf8);
    std::wstring keyword = FromUtf8(keywordUtf8);

    if (!keyword.empty()) {
        message = keyword + L"\n" + message;
    }

    if (webhook.empty()) {
        std::wcout << L"Config file not found or Webhook missing at: " << configPath << std::endl;
        std::wcout << L"Please configure DingTalkSender.ini" << std::endl;
        return 1;
    }

    if (SendDingTalkMessage(webhook, message)) {
        return 0;
    } else {
        return 1;
    }
}
