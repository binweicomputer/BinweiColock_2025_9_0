#ifndef esp_fs_webserver_H
#define esp_fs_webserver_H

#include <Arduino.h>
#include <memory>
#include <typeinfo>
#include <base64.h>
// #include <FS.h>
#include <LittleFS.h>

#define INCLUDE_EDIT_HTM
#ifdef INCLUDE_EDIT_HTM
#include "edit_htm.h"
#endif

#define INCLUDE_SETUP_HTM
#ifdef INCLUDE_SETUP_HTM
#define ARDUINOJSON_USE_LONG_LONG 1
#include <ArduinoJson.h>
// #include "setup_htm.h"
#endif

#if defined(ESP8266)
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <ESP8266HTTPUpdateServer.h> // 来自Arduino核心库，通过网页浏览器进行OTA更新
using WebServerClass = ESP8266WebServer;
using UpdateServerClass = ESP8266HTTPUpdateServer;
#elif defined(ESP32)
#include <esp_wifi.h>
#include <WebServer.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <HTTPUpdateServer.h> // 来自Arduino核心库，通过网页浏览器进行OTA更新
using WebServerClass = WebServer;
using UpdateServerClass = HTTPUpdateServer;
#endif
#include <DNSServer.h>

#ifndef DEBUG_ESP_PORT
#define DBG_OUTPUT_PORT Serial
#define DEBUG_MODE_WS false
#else
#define DBG_OUTPUT_PORT DEBUG_ESP_PORT
#endif

#if DEBUG_MODE_WS
#define DebugPrint(x) DBG_OUTPUT_PORT.print(x)
#define DebugPrintln(x) DBG_OUTPUT_PORT.println(x)
#define DebugPrintf(fmt, ...) DBG_OUTPUT_PORT.printf(fmt, ##__VA_ARGS__)
#define DebugPrintf_P(fmt, ...) DBG_OUTPUT_PORT.printf_P(fmt, ##__VA_ARGS__)
#else
#define DebugPrint(x)
#define DebugPrintln(x)
#define DebugPrintf(x, ...)
#define DebugPrintf_P(x, ...)
#endif

enum{
    MSG_OK,
    CUSTOM,
    NOT_FOUND,
    BAD_REQUEST,
    FS_ERROR
};
#define TEXT_PLAIN "text/plain"
#define FS_INIT_ERROR "FS INIT ERROR"
#define FILE_NOT_FOUND "FileNotFound"

class FSWebServer{

    // using CallbackF = std::function<void(void)>;

public:
    WebServerClass *webserver;

    FSWebServer(fs::FS &fs, WebServerClass &server);

    bool begin( int port = 80,const char *path = nullptr);

    void run();
    void onNotFound(WebServerClass::THandlerFunction fn);

    void addHandler(const Uri &uri, HTTPMethod method, WebServerClass::THandlerFunction fn);
    void addHandler(const Uri &uri, WebServerClass::THandlerFunction handler);

    void setCaptiveWebage(const char *url);

    IPAddress setAPmode(const char *ssid, const char *psk);

    IPAddress startWiFi(uint32_t timeout, const char *apSSID, const char *apPsw);

    WebServerClass *getRequest();

    void setAuth(const String &user, const String &pass){
        authUser = user;
        authPass = pass;
    }

#ifdef INCLUDE_SETUP_HTM

#define MIN_F -3.4028235E+38
#define MAX_F 3.4028235E+38

    inline bool clearOptions(){
        File file = m_filesystem->open("/DoNotTouch.json", "r");
        if (file)
        {
            file.close();
            m_filesystem->remove("/DoNotTouch.json");
            return true;
        }
        return false;
    }

    inline void addOptionBox(const char *boxTitle)
    {
        addOption("param-box", boxTitle, false);
    }

    inline void addHTML(const char *html, const char *id){
        String elementId = "raw-html-";
        elementId += id;
        String trimmed = html;
        removeWhiteSpaces(trimmed);
        addOption(elementId.c_str(), trimmed.c_str(), false);
    }

    inline void addCSS(const char *css){
        String trimmed = css;
        removeWhiteSpaces(trimmed);
        addOption("raw-css", trimmed.c_str(), false);
    }

    inline void addJavascript(const char *script){
        // String trimmed = script;
        //  removeWhiteSpaces(trimmed);
        addOption("raw-javascript", script, true, MIN_F, MAX_F, 1.0, true);
    }

    void addDropdownList(const char *label, const char **array, size_t size);

    // 仅用于向后兼容
    template <typename T>
    inline void addOption(fs::FS &fs, const char *label, T val, bool hidden = false) {
        addOption(label, val, hidden);
    }

    // 在配置网页中添加自定义选项（浮点数值）
    template <typename T>
    inline void addOption(const char *label, T val, double d_min, double d_max, double step){
        addOption(label, val, false, d_min, d_max, step);
    }

    // 在配置网页中添加自定义选项（参数类型将由变量本身推断）
    template <typename T>
    inline void addOption(const char *label, T val, bool hidden = false,
                          double d_min = MIN_F, double d_max = MAX_F, double step = 1.0, bool replace = false){
        File file = m_filesystem->open("/DoNotTouch.json", "r");
        int sz = file.size() * 1.33;
        int docSize = max(sz, 2048);
        DynamicJsonDocument doc((size_t)docSize);
        if (file) {            
            DeserializationError error = deserializeJson(doc, file);    // 如果文件存在，则加载实际配置
            if (error){
                DebugPrintln(F("无法反序列化文件，可能已损坏"));
                DebugPrintln(error.c_str());
                file.close();
                return;
            }
            file.close();
        }
        else {
            DebugPrintln(F("文件未找到，将创建新的配置文件"));
        }

        numOptions++;

        String key = label;
        if (hidden)
            key += "-hidden";

        // 唯一键名称
        if (key.equals("param-box")){
            key = key + "-" + val;
        }
        if (key.equals("raw-javascript")){
            key += numOptions;
        }

        // 如果键存在于json中且replace为false, 我们无需创建它.
        if (doc.containsKey(key.c_str()) && !replace)
            return;

        // 如果最小值、最大值、步长不等于默认值，则将其视为对象以设置其他属性
        if (d_min != MIN_F || d_max != MAX_F || step != 1.0){
            JsonObject obj = doc.createNestedObject(key);
            obj["value"] = static_cast<T>(val);
            obj["min"] = d_min;
            obj["max"] = d_max;
            obj["step"] = step;
        }else{
            doc[key] = static_cast<T>(val);
        }

        file = m_filesystem->open("/DoNotTouch.json", "w");
        if (serializeJsonPretty(doc, file) == 0){
            DebugPrintln(F("写入文件失败"));
        }
        file.close();
    }

    // 获取特定自定义选项的当前值(成功时为 true)
    template <typename T>
    bool getOptionValue(const char *label, T &var){
        File file = m_filesystem->open("/DoNotTouch.json", "r");
        DynamicJsonDocument doc(file.size() * 1.33);
        if (file){
            DeserializationError error = deserializeJson(doc, file);
            if (error){
                DebugPrintln(F("文件反序列化失败，可能已损坏"));
                DebugPrintln(error.c_str());
                file.close();
                return false;
            }
            file.close();
        }
        else
            return false;

        if (doc[label]["value"])
            var = doc[label]["value"].as<T>();
        else if (doc[label]["selected"])
            var = doc[label]["selected"].as<T>();
        else
            var = doc[label].as<T>();
        return true;
    }

    template <typename T>
    bool saveOptionValue(const char *label, T val){
        File file = m_filesystem->open("/DoNotTouch.json", "r");        // 以只读模式打开文件以保留文档内容
        DynamicJsonDocument doc(file.size() * 1.33);

        if (file){
            DeserializationError error = deserializeJson(doc, file);            //从文件中反序列化JSON文档
            if (error){
                DebugPrintln(F("反序列化文件失败, 可能已损坏"));
                DebugPrintln(error.c_str());
                file.close();
                return false;
            }
            file.close();
        }

        // 如果键不存在，则添加带有新值的键
        if (!doc.containsKey(label))
        {
            doc[label] = val;
        }else{
            // 将键为“label”的值进行更改
            JsonVariant option = doc[label];
            option.set(val);
        }

        //以写入模式打开文件并保存修改后的文档
        file = m_filesystem->open("/DoNotTouch.json", "w");
        if (!file)
            return false;
        serializeJsonPretty(doc, file);
        file.close();

        return true;
    }

#endif

private:
    int failedAttempts = 0;
    unsigned long previousMillis = 0;
    unsigned long interval = 10000;
    char m_basePath[16];
    UpdateServerClass m_httpUpdater;
    String authUser;
    String authPass;
    DNSServer m_dnsServer;
    fs::FS *m_filesystem;
    File m_uploadFile;
    bool m_fsOK = false;
    bool m_apmode = false;
    char *m_apWebpage = (char *)"/setup";
    uint32_t m_timeout = 10000;

    // 所有未定义URI的默认处理程序，用于从文件系统读取文件
    bool checkDir(char *dirname, uint8_t levels);
    void doWifiConnection();
    void doRestart();
    void replyOK();
    void getIpAddress();
    void handleRequest();
#ifdef INCLUDE_SETUP_HTM
    void removeWhiteSpaces(String &str);
    void handleSetup();
    uint8_t numOptions = 0;
#endif
    void handleIndex();
    bool handleFileRead(const String &path);
    void handleFileUpload();
    void replyToCLient(int msg_type, const char *msg);
    void checkForUnsupportedPath(String &filename, String &error);
    void setCrossOrigin();
    void handleScanNetworks();
    const char *getContentType(const char *filename);
    bool captivePortal();
    WebServerClass::THandlerFunction authMiddleware(WebServerClass::THandlerFunction fn);
    
    // 编辑页面在某些情况下很有用，但如果您只需要提供网页界面，可以禁用它
#ifdef INCLUDE_EDIT_HTM
    void handleGetEdit();
    void handleFileCreate();
    void handleFileDelete();
    void handleStatus();
    void handleFileList();
#endif
};

#endif
