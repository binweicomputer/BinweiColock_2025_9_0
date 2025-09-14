#include "Server/ServerManager.h"
#include "Commons/Globals.h"
#include "Commons/Common.h"
#include <WebServer.h>
#include <esp-fs-webserver.h>
#include <Update.h>
#include <ESPmDNS.h>
#include <LittleFS.h>
#include <WiFi.h>
#include "Drivers/DisplayManager.h"
#include "Server/UpdateManager.h"
#include "System/DateTime.h"
#include "System/LunarCalendar.h"
#include "Drivers/PeripheryManager.h"
#include "Drivers/PowerManager.h"
#include "Drivers/Bm563RTC.h"
#include <WiFiUdp.h>
#include <HTTPClient.h>
#include "Games/GameManager.h"
#include <EEPROM.h>

extern FastLED_NeoMatrix *matrix;

WiFiUDP udp;

unsigned int localUdpPort = 4210;
char incomingPacket[255];

// 缓冲区定义
#define BUFFER_SIZE 64
char dataBuffer[BUFFER_SIZE];
int bufferIndex = 0;

// 当前连接的客户端
WiFiClient currentClient = WiFiClient();
WebServer server(80);
FSWebServer mws(LittleFS, server);

// 创建一个服务器实例
WiFiServer TCPserver(8080);

// 实例化单例实例的获取器
ServerManager_ &ServerManager_::getInstance()
{
    static ServerManager_ instance;
    return instance;
}

// 初始化全局共享实例
ServerManager_ &ServerManager = ServerManager.getInstance();

void versionHandler()
{
    WebServerClass *webRequest = mws.getRequest();
    webRequest->send(200, F("text/plain"), VERSION);
}

void ServerManager_::erase(){
    DisplayManager.HSVtext(0, 6, "Reset", true, 0);
    wifi_config_t conf;
    memset(&conf, 0, sizeof(conf)); // 将结构体中的所有字节设置为0
    esp_wifi_set_config(WIFI_IF_STA, &conf);
    LittleFS.format();
    delay(200);
    formatSettings();
    delay(200);
}

void saveHandler(){
    WebServerClass *webRequest = mws.getRequest();
    
    // 特殊处理时间模式下拉菜单的值
    String timeMode;
    if (mws.getOptionValue("时间模式", timeMode)) {
        TIME_MODE = timeMode.toInt();
        // 限制在 0-6范围内
        if (TIME_MODE < 0) TIME_MODE = 0;
        if (TIME_MODE > 6) TIME_MODE = 6;
    }
    
    ServerManager.getInstance().loadSettings();
    webRequest->send(200);
}

void addHandler(){
    mws.addHandler("/api/power", HTTP_POST, []()
                   { DisplayManager.powerStateParse(mws.webserver->arg("plain").c_str()); mws.webserver->send(200,F("text/plain"),F("OK")); });
    mws.addHandler("/api/sleep", HTTP_POST, [](){ 
                    mws.webserver->send(200,F("text/plain"),F("OK"));
                    DisplayManager.setPower(false);
                    PowerManager.sleepParser(mws.webserver->arg("plain").c_str()); });
    mws.addHandler("/api/loop", HTTP_GET, []()
                   { mws.webserver->send_P(200, "application/json", DisplayManager.getAppsAsJson().c_str()); });
    mws.addHandler("/api/effects", HTTP_GET, []()
                   { mws.webserver->send_P(200, "application/json", DisplayManager.getEffectNames().c_str()); });
    mws.addHandler("/api/transitions", HTTP_GET, []()
                   { mws.webserver->send_P(200, "application/json", DisplayManager.getTransitionNames().c_str()); });
    mws.addHandler("/api/reboot", HTTP_ANY, []()
                   { mws.webserver->send(200,F("text/plain"),F("OK")); delay(200); ESP.restart(); });
    mws.addHandler("/api/rtttl", HTTP_POST, []()
                   { mws.webserver->send(200,F("text/plain"),F("OK")); PeripheryManager.playRTTTLString(mws.webserver->arg("plain").c_str()); });
    mws.addHandler("/api/sound", HTTP_POST, []()
                   { if (PeripheryManager.parseSound(mws.webserver->arg("plain").c_str())){
                    mws.webserver->send(200,F("text/plain"),F("OK")); 
                   }else{
                    mws.webserver->send(404,F("text/plain"),F("文件未找到"));  
                   }; });
    mws.addHandler("/api/moodlight", HTTP_POST, [](){
                    if (DisplayManager.moodlight(mws.webserver->arg("plain").c_str())){
                        mws.webserver->send(200, F(F("text/plain")), F("OK"));
                    }else{
                        mws.webserver->send(500, F("text/plain"), F("JSON解析错误"));
                    } });
    mws.addHandler("/api/notify", HTTP_POST, [](){
                       if (DisplayManager.generateNotification(1,mws.webserver->arg("plain").c_str())){
                        mws.webserver->send(200, F("text/plain"), F("OK"));
                       }else{
                        mws.webserver->send(500, F("text/plain"), F("JSON解析错误"));
                       } });
    mws.addHandler("/api/nextapp", HTTP_ANY, []()
                   { DisplayManager.nextApp(); mws.webserver->send(200,F("text/plain"),F("OK")); });
    mws.addHandler("/api/previousapp", HTTP_POST, []()
                   { DisplayManager.previousApp(); mws.webserver->send(200,F("text/plain"),F("OK")); });               
    mws.addHandler("/fullscreen", HTTP_GET, [](){
    String fps = mws.webserver->arg("fps");
    if (fps == "") {
        fps = "5";  // 降低默认FPS以减轻设备负担
    }   
    File file = LittleFS.open("/screenfull.html", "r");    // 从文件系统读取HTML文件
    if (!file) {
        mws.webserver->send(404, F("text/plain"), F("screenfull.html文件未找到"));        // 如果文件不存在，返回404错误
    } else {
        String finalHTML = file.readString();        // 读取文件内容
        file.close();
        finalHTML.replace("{{FPS}}", fps);
        finalHTML.replace("{{MATRIX_WIDTH}}", String(matrix->width()));
        finalHTML.replace("{{MATRIX_HEIGHT}}", String(matrix->height()));
        mws.webserver->send(200, "text/html", finalHTML.c_str());
    }
});
    mws.addHandler("/screen", HTTP_GET, [](){ 
    File file = LittleFS.open("/screen.html", "r");    // 从文件系统读取HTML文件
    if (!file) {
        mws.webserver->send(404, F("text/plain"), F("screen.html文件未找到"));        // 如果文件不存在，返回404错误
    } else {     
        String finalHTML = file.readString();   // 读取文件内容
        file.close();
        finalHTML.replace("{{MATRIX_WIDTH}}", String(matrix->width()));
        finalHTML.replace("{{MATRIX_HEIGHT}}", String(matrix->height()));
        mws.webserver->send(200, "text/html", finalHTML.c_str());
    }
});
    mws.addHandler("/backup", HTTP_GET, [](){ 
    File file = LittleFS.open("/backup.html", "r"); // 从文件系统读取HTML文件   
    if (!file) {
        mws.webserver->send(404, F("text/plain"), F("backup.html文件未找到"));        // 如果文件不存在，返回404错误
    } else {
        String finalHTML = file.readString();        // 读取文件内容
        file.close();
        mws.webserver->send(200, "text/html", finalHTML.c_str());
    }
});
    mws.addHandler("/api/notify/dismiss", HTTP_ANY, []()
                   { DisplayManager.dismissNotify(); mws.webserver->send(200,F("text/plain"),F("OK")); });
    mws.addHandler("/api/apps", HTTP_POST, []()
                   { DisplayManager.updateAppVector(mws.webserver->arg("plain").c_str()); mws.webserver->send(200,F("text/plain"),F("OK")); });
    mws.addHandler("/api/switch", HTTP_POST, [](){
        if (DisplayManager.switchToApp(mws.webserver->arg("plain").c_str())){
            mws.webserver->send(200, F("text/plain"), F("OK"));
        } else{
            mws.webserver->send(500, F("text/plain"), F("失败"));
        } });
    mws.addHandler("/api/apps", HTTP_GET, []()
                   { mws.webserver->send_P(200, "application/json", DisplayManager.getAppsWithIcon().c_str()); });
    mws.addHandler("/api/settings", HTTP_POST, []()
                   { DisplayManager.setNewSettings(mws.webserver->arg("plain").c_str()); mws.webserver->send(200,F("text/plain"),F("OK")); });
    mws.addHandler("/api/erase", HTTP_ANY, []()
                   { ServerManager.erase();  mws.webserver->send(200,F("text/plain"),F("OK"));delay(200); ESP.restart(); });
    mws.addHandler("/api/resetSettings", HTTP_ANY, []()
                   { formatSettings();   mws.webserver->send(200,F("text/plain"),F("OK"));delay(200); ESP.restart(); });
    mws.addHandler("/api/reorder", HTTP_POST, []()
                   { DisplayManager.reorderApps(mws.webserver->arg("plain").c_str()); mws.webserver->send(200,F("text/plain"),F("OK")); });
    mws.addHandler("/api/settings", HTTP_GET, []()
                   { mws.webserver->send_P(200, "application/json", DisplayManager.getSettings().c_str()); });
    mws.addHandler("/api/custom", HTTP_POST, [](){ 
                    if (DisplayManager.parseCustomPage(mws.webserver->arg("name"),mws.webserver->arg("plain").c_str(),false)){
                        mws.webserver->send(200,F("text/plain"),F("OK")); 
                    }else{
                        mws.webserver->send(500,F("text/plain"),F("JSON解析错误")); 
                    } });
    mws.addHandler("/api/stats", HTTP_GET, []()
                   { mws.webserver->send_P(200, "application/json", DisplayManager.getStats().c_str()); });
    mws.addHandler("/api/screen", HTTP_GET, []()
                   { mws.webserver->send_P(200, "application/json", DisplayManager.ledsAsJson().c_str()); });
    mws.addHandler("/api/indicator1", HTTP_POST, [](){ 
                    if (DisplayManager.indicatorParser(1,mws.webserver->arg("plain").c_str())){
                     mws.webserver->send(200,F("text/plain"),F("OK")); 
                    }else{
                         mws.webserver->send(500,F("text/plain"),F("JSON解析错误")); 
                    } });
    mws.addHandler("/api/indicator2", HTTP_POST, []() { 
                    if (DisplayManager.indicatorParser(2,mws.webserver->arg("plain").c_str())){
                     mws.webserver->send(200,F("text/plain"),F("OK")); 
                    }else{
                         mws.webserver->send(500,F("text/plain"),F("JSON解析错误")); 
                    } });
    mws.addHandler("/api/indicator3", HTTP_POST, []() { 
                    if (DisplayManager.indicatorParser(3,mws.webserver->arg("plain").c_str())){
                     mws.webserver->send(200,F("text/plain"),F("OK")); 
                    }else{
                         mws.webserver->send(500,F("text/plain"),F("JSON解析错误")); 
                    } });
    mws.addHandler("/api/doupdate", HTTP_POST, [](){ 
                    if (UpdateManager.checkUpdate(true)){
                        mws.webserver->send(200,F("text/plain"),F("OK"));
                        UpdateManager.updateFirmware();
                    }else{
                        mws.webserver->send(404,F("text/plain"),"未找到更新");    
                    } });
    mws.addHandler("/api/r2d2", HTTP_POST, []()
                   { PeripheryManager.r2d2(mws.webserver->arg("plain").c_str()); mws.webserver->send(200,F("text/plain"),F("OK")); });
    
    // 添加矩阵配置信息API端点
    mws.addHandler("/api/config/matrix", HTTP_GET, []() {
        StaticJsonDocument<100> doc;
        doc["width"] = MATRIX_WIDTH;
        doc["height"] = MATRIX_HEIGHT;
        
        String jsonString;
        serializeJson(doc, jsonString);
        mws.webserver->send(200, F("application/json"), jsonString);
    });
    
    // 添加手动设置RTC时间的API端点
    mws.addHandler("/api/rtc/set", HTTP_POST, []() {
        String jsonString = mws.webserver->arg("plain");
        StaticJsonDocument<200> doc;
        DeserializationError error = deserializeJson(doc, jsonString);
        
        if (error) {
            mws.webserver->send(400, F("text/plain"), F("JSON解析错误"));
            return;
        }
        
        if (doc.containsKey("year") && doc.containsKey("month") && doc.containsKey("day") && 
            doc.containsKey("hour") && doc.containsKey("minute") && doc.containsKey("second")) {
            
            int year = doc["year"];
            int month = doc["month"];
            int day = doc["day"];
            int hour = doc["hour"];
            int minute = doc["minute"];
            int second = doc["second"]; 

            bmc8563RTC.SetBm8563Time(year, month, day, hour, minute, second);
            
            mws.webserver->send(200, F("text/plain"), F("RTC时间设置成功"));
        } else {
            mws.webserver->send(400, F("text/plain"), F("缺少必要参数"));
        }
    });
      // 添加网络时间同步API端点
    mws.addHandler("/api/rtc/sync", HTTP_POST, []() {
        if (WiFi.status() != WL_CONNECTED) {
            mws.webserver->send(503, F("text/plain"), F("WiFi未连接"));
            return;
        }

        // 调用RTC的网络时间同步函数
        bmc8563RTC.syncTimeWithNetwork();
        mws.webserver->send(200, F("text/plain"), F("网络时间同步完成"));
    });   
}

void ServerManager_::setup(){
    esp_wifi_set_max_tx_power(80); // 82 * 0.25 dBm = 20.5 dBm
    esp_wifi_set_ps(WIFI_PS_NONE); // 禁用省电模式
    if (!local_IP.fromString(NET_IP) || !gateway.fromString(NET_GW) || !subnet.fromString(NET_SN) || !primaryDNS.fromString(NET_PDNS) || !secondaryDNS.fromString(NET_SDNS))
        NET_STATIC = false;
    if (NET_STATIC){
        WiFi.config(local_IP, gateway, subnet, primaryDNS, secondaryDNS);
    }
    WiFi.setHostname(HOSTNAME.c_str()); // 定义主机名
    myIP = mws.startWiFi(AP_TIMEOUT * 1000, HOSTNAME.c_str(), "12345678");
    isConnected = !(myIP == IPAddress(192, 168, 4, 1));
    if (DEBUG_MODE)
        DEBUG_PRINTF("我的IP: %d.%d.%d.%d", (int)myIP[0], (int)myIP[1], (int)myIP[2], (int)myIP[3]);
    mws.setAuth(AUTH_USER, AUTH_PASS);
    if (isConnected){
        date_time.begin(NTP_TZ.c_str(), use24format, NTP_SERVER, posixTZ);

        mws.addOptionBox("网络");
        mws.addOption("静态IP", NET_STATIC);
        mws.addOption("本地IP", NET_IP);
        mws.addOption("网关", NET_GW);
        mws.addOption("子网掩码", NET_SN);
        mws.addOption("主DNS", NET_PDNS);
        mws.addOption("备用DNS", NET_SDNS);

        mws.addOptionBox("MQTT");
        mws.addOption("代理", MQTT_HOST);
        mws.addOption("端口", MQTT_PORT);
        mws.addOption("用户名", MQTT_USER);
        mws.addOption("密码", MQTT_PASS);
        mws.addOption("前缀", MQTT_PREFIX);
        mws.addOption("Homeassistant发现", HA_DISCOVERY);

        mws.addOptionBox("时间");       
        mws.addOption("时间格式", TIME_FORMAT);
        mws.addOption("日期格式", DATE_FORMAT);
        mws.addOption("NTP服务器", NTP_SERVER);
        // mws.addOption("时区", posixTZ); 
        mws.addOption("时区", NTP_TZ);          
        // 时间模式下拉菜单（限制 0-6）
        const char* timeModeOptions[] = {"0", "1", "2", "3", "4", "5", "6"};
        mws.addDropdownList("时间模式", timeModeOptions, 7);
        // 设置当前值为默认选中
        String currentTimeMode = String(TIME_MODE);
        mws.saveOptionValue("时间模式", currentTimeMode);       
        mws.addHTML("<p>在<a href='https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv' target='_blank' rel='noopener noreferrer'>posix_tz_db</a>找到您的时区.</p>", "tz_link");
        mws.addOption("24小时制", use24format);
        mws.addOption("周一启动", START_ON_MONDAY);  

        mws.addOptionBox("图标");
        File htmlFile = LittleFS.open("/custom.html", "r");        // 从文件系统读取HTML文件
        if (htmlFile) {
            String htmlContent = htmlFile.readString();
            htmlFile.close();
            mws.addHTML(htmlContent.c_str(), "icon_html");
        }        
        
        File cssFile = LittleFS.open("/custom.css", "r");// 从文件系统读取CSS文件
        if (cssFile) {
            String cssContent = cssFile.readString();
            cssFile.close();
            mws.addCSS(cssContent.c_str());
        }        
       
        File jsFile = LittleFS.open("/custom.js", "r"); // 从文件系统读取JavaScript文件
        if (jsFile) {
            String jsContent = jsFile.readString();
            jsFile.close();
            mws.addJavascript(jsContent.c_str());
        }

        mws.addOptionBox("认证");
        mws.addOption("认证用户名", AUTH_USER);
        mws.addOption("认证密码", AUTH_PASS);
        mws.addHandler("/save", HTTP_POST, saveHandler);
        addHandler();
        udp.begin(localUdpPort);
        if (DEBUG_MODE)
            DEBUG_PRINTLN(F("Web服务器已加载"));
    }
    mws.addHandler("/version", HTTP_GET, versionHandler);
    mws.begin(WEB_PORT);

    if (!MDNS.begin(HOSTNAME)) {
        if (DEBUG_MODE)
            DEBUG_PRINTLN(F("mDNS启动错误"));
    }
    else{
        MDNS.addService("http", "tcp", 80);
        MDNS.addService("awtrix", "tcp", 80);
        if (uniqueID && strlen(uniqueID) > 0) {
            MDNS.addServiceTxt("awtrix", "tcp", "id", uniqueID);
        } else {
            uniqueID = getID();
            MDNS.addServiceTxt("awtrix", "tcp", "id", uniqueID);
        }
        MDNS.addServiceTxt("awtrix", "tcp", "name", HOSTNAME.c_str());
        MDNS.addServiceTxt("awtrix", "tcp", "type", "awtrix3");
        if (DEBUG_MODE) {
            DEBUG_PRINTLN(F("mDNS服务启动成功... "));
            DEBUG_PRINTF("您可以通过以下地址访问设备:");
            DEBUG_PRINTF("1. http://%s", HOSTNAME.c_str());
            DEBUG_PRINTF("2. http://%d.%d.%d.%d\n", (int)myIP[0], (int)myIP[1], (int)myIP[2], (int)myIP[3]);
        }
    }

    TCPserver.begin();
    TCPserver.setNoDelay(true);
}

void ServerManager_::tick(){
    mws.run();

    if (!AP_MODE){
        int packetSize = udp.parsePacket();
        if (packetSize){
            int len = udp.read(incomingPacket, 255);
            if (len > 0){
                incomingPacket[len] = 0;
            }
            if (strcmp(incomingPacket, "FIND_AWTRIX") == 0){
                udp.beginPacket(udp.remoteIP(), 4211);
                if (WEB_PORT != 80){
                    char buffer[128];
                    sprintf(buffer, "%s:%d", HOSTNAME.c_str(), WEB_PORT);
                    udp.printf(buffer);
                }
                else {
                    udp.printf(HOSTNAME.c_str());
                }

                udp.endPacket();
            }
        }
    }

    if (!currentClient || !currentClient.connected()) {
        if (TCPserver.hasClient()) {
            if (currentClient) {
                currentClient.stop();
                Serial.println("之前的客户端已断开，接受新客户端。");
            }
            currentClient = TCPserver.available();
            Serial.println("新客户端已连接。");
        }
    }

    if (currentClient && currentClient.connected()) {
        while (currentClient.available()) {
            char incomingByte = currentClient.read();            
            if (incomingByte == '\n') {
                dataBuffer[bufferIndex] = '\0';               
                GameManager.ControllerInput(dataBuffer);
                bufferIndex = 0;
            }
            else if (incomingByte != '\r') {
                if (bufferIndex < BUFFER_SIZE - 1) {
                    dataBuffer[bufferIndex++] = incomingByte;
                }
                else {
                    bufferIndex = 0;
                }
            }
        }
    }
}

void ServerManager_::sendTCP(String message){
    if (currentClient && currentClient.connected()) {
        currentClient.print(message);
    }
}

void ServerManager_::loadSettings(){    
    if (LittleFS.exists("/DoNotTouch.json")){
        File file = LittleFS.open("/DoNotTouch.json", "r");
        DynamicJsonDocument doc(file.size() * 1.33);
        DeserializationError error = deserializeJson(doc, file);
        if (error) {
            if (DEBUG_MODE) {
                DEBUG_PRINTLN(F("解析DoNotTouch.json文件失败"));
            }
            return;
        }

        NTPSERVER = doc["NTP Server"].as<String>();
        NTP_TZ = doc["Timezone"].as<String>();
        MQTT_HOST = doc["Broker"].as<String>();
        MQTT_PORT = doc["Port"].as<uint16_t>();
        MQTT_USER = doc["Username"].as<String>();
        MQTT_PASS = doc["Password"].as<String>();
        MQTT_PREFIX = doc["Prefix"].as<String>();
        MQTT_PREFIX.trim();
        NET_STATIC = doc["Static IP"];
        HA_DISCOVERY = doc["Homeassistant Discovery"];
        NET_IP = doc["Local IP"].as<String>();
        NET_GW = doc["Gateway"].as<String>();
        NET_SN = doc["Subnet"].as<String>();
        NET_PDNS = doc["Primary DNS"].as<String>();
        NET_SDNS = doc["Secondary DNS"].as<String>();
        if (doc["Auth Username"].is<String>())
            AUTH_USER = doc["Auth Username"].as<String>();
        if (doc["Auth Password"].is<String>())
            AUTH_PASS = doc["Auth Password"].as<String>();

        file.close();
        DisplayManager.applyAllSettings();
        if (DEBUG_MODE)
            DEBUG_PRINTLN(F("Web服务器配置已加载"));
        doc.clear();
        return;
    }
    else if (DEBUG_MODE)
        DEBUG_PRINTLN(F("Web服务器配置文件不存在"));
    return;
}

void ServerManager_::sendButton(byte btn, bool state){
    if (BUTTON_CALLBACK == "")
        return;
    static bool btn0State, btn1State, btn2State;
    String payload;
    switch (btn)  {
    case 0:
        if (btn0State != state){
            btn0State = state;
            payload = "button=left&state=" + String(state) + "&uid=" + uniqueID;
        }
        break;
    case 1:
        if (btn1State != state) {
            btn1State = state;
            payload = "button=middle&state=" + String(state) + "&uid=" + uniqueID;
        }
        break;
    case 2:
        if (btn2State != state){
            btn2State = state;
            payload = "button=right&state=" + String(state) + "&uid=" + uniqueID;
        }
        break;
    default:
        return;
    }
    if (!payload.isEmpty()){
        HTTPClient http;
        http.begin(BUTTON_CALLBACK);
        http.addHeader("Content-Type", "application/x-www-form-urlencoded");
        http.POST(payload);
        http.end();
    }
}