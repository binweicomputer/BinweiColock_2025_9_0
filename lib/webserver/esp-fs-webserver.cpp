#include "esp-fs-webserver.h"

FSWebServer::FSWebServer(fs::FS &fs, WebServerClass &server)
{
    m_filesystem = &fs;
    webserver = &server;
    m_basePath[0] = '\0';
}

WebServerClass *FSWebServer::getRequest()
{
    return webserver;
}

void FSWebServer::run()
{
    webserver->handleClient();
    if (m_apmode)
        m_dnsServer.processNextRequest();

    unsigned long currentMillis = millis();
    if ((WiFi.status() != WL_CONNECTED) && (currentMillis - previousMillis >= interval) && !m_apmode)
    {
        Serial.println("重新连接WiFi...");
        WiFi.disconnect();
        WiFi.reconnect();
        previousMillis = currentMillis;
    }
}

void FSWebServer::addHandler(const Uri &uri, HTTPMethod method, WebServerClass::THandlerFunction fn)
{
    webserver->on(uri, method, authMiddleware(fn));
}

void FSWebServer::onNotFound(WebServerClass::THandlerFunction fn)
{
    webserver->onNotFound(fn);
}

void FSWebServer::addHandler(const Uri &uri, WebServerClass::THandlerFunction handler)
{

    addHandler(uri, HTTP_ANY, handler);
}

// 列出所选文件系统中保存的所有文件
bool FSWebServer::checkDir(char *dirname, uint8_t levels)
{
    if (dirname[0] != '/')
        dirname[0] = '/';
    File root = m_filesystem->open(dirname, "r");
    if (!root)
    {
        DebugPrintln("- 无法打开目录\n");
        return false;
    }
    if (!root.isDirectory())
    {
        DebugPrintln(" - 不是一个目录\n");
        return false;
    }
    File file = root.openNextFile();
    while (file)
    {
        if (file.isDirectory())
        {
            char dir[16];
            strcpy(dir, "/");
            strcat(dir, file.name());
            DebugPrintf("DIR : %s\n", dir);
            checkDir(dir, levels - 1);
        }
        else
        {
            DebugPrintf("  FILE: %s\tSIZE: %d\n", file.name(), file.size());
        }
        file = root.openNextFile();
    }
    return true;
}

bool FSWebServer::begin( int port,const char *path)
{
    DebugPrintln("\n列出 webserver 的文件: ");
    if (path != nullptr)
        strcpy(m_basePath, path);

    m_fsOK = checkDir(m_basePath, 2);

#ifdef INCLUDE_EDIT_HTM
    addHandler("/status", HTTP_GET, std::bind(&FSWebServer::handleStatus, this));
    addHandler("/list", HTTP_GET, std::bind(&FSWebServer::handleFileList, this));
    addHandler("/edit", HTTP_GET, std::bind(&FSWebServer::handleGetEdit, this));
    addHandler("/edit", HTTP_PUT, std::bind(&FSWebServer::handleFileCreate, this));
    addHandler("/edit", HTTP_DELETE, std::bind(&FSWebServer::handleFileDelete, this));
#endif
    webserver->onNotFound(authMiddleware(std::bind(&FSWebServer::handleRequest, this)));
    addHandler("/favicon.ico", HTTP_GET, std::bind(&FSWebServer::replyOK, this));
    addHandler("/", HTTP_GET, std::bind(&FSWebServer::handleIndex, this));
#ifdef INCLUDE_SETUP_HTM
    addHandler("/setup", HTTP_GET, std::bind(&FSWebServer::handleSetup, this));
#endif
    addHandler("/scan", HTTP_GET, std::bind(&FSWebServer::handleScanNetworks, this));
    addHandler("/connect", HTTP_POST, std::bind(&FSWebServer::doWifiConnection, this));
    addHandler("/restart", HTTP_GET, std::bind(&FSWebServer::doRestart, this));
    addHandler("/ipaddress", HTTP_GET, std::bind(&FSWebServer::getIpAddress, this));

    // 强制门户重定向
    webserver->on("/redirect", HTTP_GET, std::bind(&FSWebServer::captivePortal, this));
    // Windows
    webserver->on("/connecttest.txt", HTTP_GET, std::bind(&FSWebServer::captivePortal, this));
    // Apple
    webserver->on("/hotspot-detect.html", HTTP_GET, std::bind(&FSWebServer::captivePortal, this));
    // Android
    webserver->on("/generate_204", HTTP_GET, std::bind(&FSWebServer::captivePortal, this));
    webserver->on("/gen_204", HTTP_GET, std::bind(&FSWebServer::captivePortal, this));

    // 上传文件
    // - 第一个回调函数在请求结束后调用，并传入所有解析后的参数
    // - 第二个回调函数处理该位置的文件上传
    webserver->on("/edit", HTTP_POST, std::bind(&FSWebServer::replyOK, this), authMiddleware(std::bind(&FSWebServer::handleFileUpload, this)));

    // 通过网页浏览器进行OTA更新
    m_httpUpdater.setup(webserver, authUser, authPass);

    webserver->enableCORS(true);

    webserver->setContentLength(1024);
    webserver->begin(port);

    return true;
}

WebServerClass::THandlerFunction FSWebServer::authMiddleware(WebServerClass::THandlerFunction fn)
{
    if (authUser.isEmpty() || m_apmode)
    {
        return fn;
    }

    return [this, fn]()
    {
        if (!webserver->authenticate(authUser.c_str(), authPass.c_str()))
        {
            return webserver->requestAuthentication();
        }

        fn();
    };
}

void FSWebServer::setCaptiveWebage(const char *url)
{
    m_apWebpage = (char *)realloc(m_apWebpage, sizeof(url));
    strcpy(m_apWebpage, url);
}

IPAddress FSWebServer::setAPmode(const char *ssid, const char *psk)
{
    m_apmode = true;
    WiFi.mode(WIFI_AP_STA);
    WiFi.persistent(false);
    WiFi.softAP(ssid, psk);
    /* 将所有域名的DNS服务器重定向到apIP */
    m_dnsServer.setErrorReplyCode(DNSReplyCode::NoError);
    m_dnsServer.start(53, "*", WiFi.softAPIP());
    return WiFi.softAPIP();
}

IPAddress FSWebServer::startWiFi(uint32_t timeout, const char *apSSID, const char *apPsw)
{
    IPAddress ip;
    m_timeout = timeout;
    WiFi.mode(WIFI_STA);

    const char *_ssid;
    const char *_pass;

    wifi_config_t conf;
    esp_wifi_get_config(WIFI_IF_STA, &conf);
  
    _ssid = reinterpret_cast<const char *>(conf.sta.ssid);
    _pass = reinterpret_cast<const char *>(conf.sta.password);

    char *my_ssid = new char[33];
    strncpy(my_ssid, _ssid, 32);
    my_ssid[32] = '\0';
    _ssid = my_ssid;

    if (strlen(_ssid) && strlen(_pass))
    {
        WiFi.begin(_ssid, _pass, 0, 0, true);
        Serial.print(F("正在连接 "));
        Serial.println(_ssid);

        uint32_t startTime = millis();
        while (WiFi.status() != WL_CONNECTED)
        {
            delay(300);
            Serial.print(".");
            if (WiFi.status() == WL_CONNECTED)
            {
                ip = WiFi.localIP();
                WiFi.persistent(true);
                delete[] my_ssid;
                return ip;
            }
            // 如果一段时间后没有连接，请进入接入点模式
            if (millis() - startTime > m_timeout)
            {
                Serial.println(F("一段时间无连接 -> 进入接入点模式"));
                break;
            }
        }
    }

    if (apSSID != nullptr && apPsw != nullptr)
        setAPmode(apSSID, apPsw);
    else
        setAPmode("ESP_AP", "123456789");

    WiFi.begin();
    ip = WiFi.softAPIP();
    Serial.print(F("\nAP模式。\n服务器IP地址: "));
    Serial.println(ip);
    Serial.println();
    delete[] my_ssid;
    return ip;
}

////////////////////////////////  WiFi  /////////////////////////////////////////

/**
 * 如果我们收到另一个域的请求，则重定向到强制门户.
 */
bool FSWebServer::captivePortal()
{
    IPAddress ip = webserver->client().localIP();
    char serverLoc[sizeof("https:://255.255.255.255/") + sizeof(m_apWebpage) + 1];
    snprintf(serverLoc, sizeof(serverLoc), "http://%d.%d.%d.%d%s", ip[0], ip[1], ip[2], ip[3], m_apWebpage);

    // 如果主机头不是服务器IP，则重定向，防止重定向循环
    if (strcmp(serverLoc, webserver->hostHeader().c_str()))
    {
        webserver->sendHeader(F("Location"), serverLoc, true);
        webserver->send(302, F("text/html"), ""); // 空内容会抑制Content-length头，因此我们必须自行关闭套接字。.
        webserver->client().stop();               // 需要停止，因为我们没有发送内容长度
        return true;
    }
    return false;
}

void FSWebServer::handleRequest()
{
    if (!m_fsOK)
    {
        replyToCLient(FS_ERROR, PSTR(FS_INIT_ERROR));
        return;
    }
#if defined(ESP32)
    String _url = WebServer::urlDecode(webserver->uri());
#elif defined(ESP8266)
    String _url = ESP8266WebServer::urlDecode(webserver->uri());
#endif
    // 首先尝试从文件系统中查找并返回请求的文件，
    // 如果失败，则返回带有调试信息的404页面
    // Serial.print("urlDecode: ");
    // Serial.println(_url);
    if (handleFileRead(_url))
        return;
    else
        replyToCLient(NOT_FOUND, PSTR(FILE_NOT_FOUND));
}

void FSWebServer::getIpAddress()
{
    webserver->send(200, "text/json", WiFi.localIP().toString());
}

void FSWebServer::doRestart()
{
    Serial.println("RESTART");
    webserver->send(200, "text/json;charset=UTF-8", "即将重启ESP");
    delay(500);
    ESP.restart();
}

void FSWebServer::doWifiConnection()
{
    String ssid, pass;
    bool persistent = true;
    WiFi.mode(WIFI_AP_STA);

    if (webserver->hasArg("ssid"))
    {
        ssid = webserver->arg("ssid");
    }

    if (webserver->hasArg("password"))
    {
        pass = webserver->arg("password");
    }

    if (webserver->hasArg("persistent"))
    {
        String pers = webserver->arg("persistent");
        if (pers.equals("false"))
        {
            persistent = false;
        }
    }

    if (WiFi.status() == WL_CONNECTED)
    {

        IPAddress ip = WiFi.localIP();
        String resp = "ESP 当前已连接到 WiFi 网络.<br><br>"
                      "实际连接将被关闭，并将尝试重新建立连接。 <b>";
        resp += ssid;
        resp += "</b> WiFi网络.";
        webserver->send(200, "text/plain;charset=UTF-8", resp);

        delay(500);
        Serial.println("断开当前WiFi网络...");
        WiFi.disconnect();
    }

    if (ssid.length() && pass.length())
    {
        // 尝试连接到新的SSID
        Serial.print("\n正在连接 ");
        Serial.println(ssid);
        WiFi.begin(ssid.c_str(), pass.c_str(), 0, 0, true);

        uint32_t beginTime = millis();
        while (WiFi.status() != WL_CONNECTED)
        {
            delay(300);
            Serial.print("*.*");
            if (millis() - beginTime > m_timeout)
                break;
        }
        // reply to client
        if (WiFi.status() == WL_CONNECTED)
        {
            // WiFi.softAPdisconnect();
            IPAddress ip = WiFi.localIP();
            Serial.print("\n已连接到Wifi! IP地址: ");
            Serial.println(ip);
            webserver->send(200, "text/plain;charset=UTF-8", ip.toString());
            m_apmode = false;
            delay(500);
            ESP.restart();
            // 将当前WiFi配置保存到闪存中
            if (persistent)
            {
#if defined(ESP8266)
                struct station_config stationConf;
                wifi_station_get_config_default(&stationConf);
                // 清除之前的配置
                memset(&stationConf, 0, sizeof(stationConf));
                os_memcpy(&stationConf.ssid, ssid.c_str(), ssid.length());
                os_memcpy(&stationConf.password, pass.c_str(), pass.length());
                wifi_set_opmode(STATION_MODE);
                wifi_station_set_config(&stationConf);
#elif defined(ESP32)
                wifi_config_t stationConf;
                esp_wifi_get_config(WIFI_IF_STA, &stationConf);
                // 清除之前的配置
                memset(&stationConf, 0, sizeof(stationConf));
                memcpy(&stationConf.sta.ssid, ssid.c_str(), ssid.length());
                memcpy(&stationConf.sta.password, pass.c_str(), pass.length());
                esp_wifi_set_config(WIFI_IF_STA, &stationConf);
#endif
            }
            else
            {
#if defined(ESP8266)
                struct station_config stationConf;
                wifi_station_get_config_default(&stationConf);
                // 清除之前的配置
                memset(&stationConf, 0, sizeof(stationConf));
                wifi_station_set_config(&stationConf);
#elif defined(ESP32)
                wifi_config_t stationConf;
                esp_wifi_get_config(WIFI_IF_STA, &stationConf);
                // 清除之前的配置
                memset(&stationConf, 0, sizeof(stationConf));
                esp_wifi_set_config(WIFI_IF_STA, &stationConf);
#endif
            }
        }
        else
            webserver->send(500, "text/plain; charset=UTF-8", "连接错误，可能是密码错误?");
    }
    webserver->send(500, "text/plain; charset=UTF-8", "提供的凭据错误");
}

void FSWebServer::setCrossOrigin()
{
    webserver->sendHeader(F("Access-Control-Allow-Origin"), F("*"));
    webserver->sendHeader(F("Access-Control-Max-Age"), F("600"));
    webserver->sendHeader(F("Access-Control-Allow-Methods"), F("PUT,POST,GET,OPTIONS"));
    webserver->sendHeader(F("Access-Control-Allow-Headers"), F("*"));
};

void FSWebServer::handleScanNetworks()
{
    String jsonList = "[";
    DebugPrint("扫描WiFi网络...");
    int n = WiFi.scanNetworks();
    DebugPrintln(" 完成.");
    if (n == 0)
    {
        DebugPrintln("未找到网络");
        webserver->send(200, "text/json", "[]");
        return;
    }
    else
    {
        DebugPrint(n);
        DebugPrintln(" 找到的网络:");

        for (int i = 0; i < n; ++i)
        {
            String ssid = WiFi.SSID(i);
            int rssi = WiFi.RSSI(i);
#if defined(ESP8266)
            String security = WiFi.encryptionType(i) == AUTH_OPEN ? "none" : "enabled";
#elif defined(ESP32)
            String security = WiFi.encryptionType(i) == WIFI_AUTH_OPEN ? "none" : "enabled";
#endif
            jsonList += "{\"ssid\":\"";
            jsonList += ssid;
            jsonList += "\",\"strength\":\"";
            jsonList += rssi;
            jsonList += "\",\"security\":";
            jsonList += security == "none" ? "false" : "true";
            jsonList += ssid.equals(WiFi.SSID()) ? ",\"selected\": true" : "";
            jsonList += i < n - 1 ? "}," : "}";
        }
        jsonList += "]";
    }
    webserver->send(200, "text/json", jsonList);
    DebugPrintln(jsonList);
}

#ifdef INCLUDE_SETUP_HTM

void FSWebServer::addDropdownList(const char *label, const char **array, size_t size)
{
    File file = m_filesystem->open("/DoNotTouch.json", "r");
    int sz = file.size() * 1.33;
    int docSize = max(sz, 2048);
    DynamicJsonDocument doc((size_t)docSize);
    if (file)
    {
        // 如果文件存在，则加载实际配置
        DeserializationError error = deserializeJson(doc, file);
        if (error)
        {
            DebugPrintln(F("文件反序列化失败，可能已损坏"));
            DebugPrintln(error.c_str());
            file.close();
            return;
        }
        file.close();
    }
    else
    {
        DebugPrintln(F("文件未找到，将创建新的配置文件"));
    }

    numOptions++;

    // 如果键存在于json中，我们就不需要创建它.
    if (doc.containsKey(label))
        return;

    JsonObject obj = doc.createNestedObject(label);
    obj["selected"] = array[0]; // 默认选择第一个元素
    JsonArray arr = obj.createNestedArray("values");
    for (int i = 0; i < size; i++)
    {
        arr.add(array[i]);
    }

    file = m_filesystem->open("/DoNotTouch.json", "w");
    if (serializeJsonPretty(doc, file) == 0)
    {
        DebugPrintln(F("写入文件失败"));
    }
    file.close();
}

void FSWebServer::removeWhiteSpaces(String &str)
{
    const char noChars[] = {'\n', '\r', '\t'};
    int pos = -1;
    // 删除不可打印字符
    for (int i = 0; i < sizeof(noChars); i++)
    {
        pos = str.indexOf(noChars[i]);
        while (pos > -1)
        {
            str.replace(String(noChars[i]), "");
            pos = str.indexOf(noChars[i]);
        }
    }
    // 删除多余的空格
    pos = str.indexOf("  ");
    while (pos > -1)
    {
        str.replace("  ", " ");
        pos = str.indexOf("  ");
    }
}

void FSWebServer::handleSetup()
{
    // webserver->sendHeader(PSTR("Content-Encoding"), "gzip");
    // webserver->send_P(200, "text/html", SETUP_HTML, SETUP_HTML_SIZE);
    handleFileRead("/setup.html");
}
 #endif

void FSWebServer::handleIndex(){
    if (m_filesystem->exists("/index.htm")) {
        handleFileRead("/index.htm");
    }
    else if (m_filesystem->exists("/index.html")){
        handleFileRead("/index.html");
    }
    else if (m_filesystem->exists("/setup.html")){
        handleFileRead("/setup.html");
    }else{
        webserver->send(404, "text/plain", "File Not Found");
    }
}

/*
    从文件系统中读取给定文件并将其流式传输回客户端
*/
bool FSWebServer::handleFileRead(const String &uri){
    String path = m_basePath;
    path = uri;

    DebugPrintln("handleFileRead: " + path);
    if (path.endsWith("/")) {
        path += "index.htm";
    }
    String pathWithGz = path + ".gz";

    if (m_filesystem->exists(pathWithGz) || m_filesystem->exists(path)) {
        if (m_filesystem->exists(pathWithGz)){
            path += ".gz";
        }
        const char *contentType = getContentType(path.c_str());
        
        // 为特定文件添加缓存控制头，特别是DoNotTouch.json
        if (path.indexOf("DoNotTouch.json") >= 0) {
            // 禁用缓存，确保每次都能获取最新内容
            webserver->sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
            webserver->sendHeader("Pragma", "no-cache");
            webserver->sendHeader("Expires", "0");
        } else {
            // 对于其他文件，设置合理的缓存策略
            webserver->sendHeader("Cache-Control", "public, max-age=3600"); // 1小时缓存
        }
        
        File file = m_filesystem->open(path, "r");
        if (webserver->streamFile(file, contentType) != file.size()) {
            DebugPrintln(PSTR("发送的数据少于预期!"));
            // webserver->stop();
        }
        file.close();
        return true;
    }
    return false;
}

/*
    处理文件上传请求
*/
void FSWebServer::handleFileUpload(){
    if (webserver->uri() != "/edit"){
        return;
    }
    HTTPUpload &upload = webserver->upload();
    if (upload.status == UPLOAD_FILE_START) {
        String filename = upload.filename;
        String result;
        // 确保路径始终以“/”开头
        if (!filename.startsWith("/")){
            filename = "/" + filename;
        }
        checkForUnsupportedPath(filename, result);
        if (result.length() > 0) {
            replyToCLient(FS_ERROR, PSTR("INVALID FILENAME"));
            return;
        }

        DebugPrintf_P(PSTR("处理文件上传名称: %s\n"), filename.c_str());
        m_uploadFile = m_filesystem->open(filename, "w");
        if (!m_uploadFile) {
            replyToCLient(FS_ERROR, PSTR("CREATE FAILED"));
            return;
        }
        DebugPrintf_P(PSTR("上传：开始，文件名: %s\n"), filename.c_str());
    }
    else if (upload.status == UPLOAD_FILE_WRITE) {
        if (m_uploadFile)  {
            size_t bytesWritten = m_uploadFile.write(upload.buf, upload.currentSize);
            if (bytesWritten != upload.currentSize){
                replyToCLient(FS_ERROR, PSTR("WRITE FAILED"));
                return;
            }
        }
        DebugPrintf_P(PSTR("上传：写入，字节: %d\n"), upload.currentSize);
    }
    else if (upload.status == UPLOAD_FILE_END) {
        if (m_uploadFile) {
            m_uploadFile.close();
        }
        DebugPrintf_P(PSTR("上传：结束，大小: %d\n"), upload.totalSize);
    }
}

void FSWebServer::replyOK(){
    replyToCLient(OK, "");
}

void FSWebServer::replyToCLient(int msg_type = 0, const char *msg = ""){
    // webserver->sendHeader("Access-Control-Allow-Origin", "*");
    switch (msg_type)
    {
    case OK:
        webserver->send(200, FPSTR(TEXT_PLAIN), "");
        break;
    case CUSTOM:
        webserver->send(200, FPSTR(TEXT_PLAIN), msg);
        break;
    case NOT_FOUND:
        if (webserver->method() == HTTP_OPTIONS) {
            webserver->send(204); //预检CORS OPTIONS请求应返回OK状态
        }
        else {
            webserver->send(404, FPSTR(TEXT_PLAIN), msg);
        }
        break;
    case BAD_REQUEST:
        webserver->send(400, FPSTR(TEXT_PLAIN), msg);
        break;
    case FS_ERROR:
        webserver->send(500, FPSTR(TEXT_PLAIN), msg);
        break;
    }
}

/*
    检查文件名是否包含FSBrowser不支持的字符组合（尽管在SPIFFS上是有效的）。
如果支持则返回空字符串，如果不支持则返回错误详情。
*/
void FSWebServer::checkForUnsupportedPath(String &filename, String &error){
    if (!filename.startsWith("/")){
        error += PSTR(" !! NO_LEADING_SLASH !! ");
    }
    if (filename.indexOf("//") != -1) {
        error += PSTR(" !! DOUBLE_SLASH !! ");
    }
    if (filename.endsWith("/")) {
        error += PSTR(" ! TRAILING_SLASH ! ");
    }
    DebugPrintln(filename);
    DebugPrintln(error);
}

const char *FSWebServer::getContentType(const char *filename){
    if (webserver->hasArg("download")) return PSTR("application/octet-stream");
    else if (strstr(filename, ".htm")) return PSTR("text/html");
    else if (strstr(filename, ".html")) return PSTR("text/html");
    else if (strstr(filename, ".css")) return PSTR("text/css");
    else if (strstr(filename, ".sass")) return PSTR("text/css");
    else if (strstr(filename, ".js")) return PSTR("application/javascript");
    else if (strstr(filename, ".png")) return PSTR("image/png");
    else if (strstr(filename, ".svg"))  return PSTR("image/svg+xml");
    else if (strstr(filename, ".gif")) return PSTR("image/gif");
    else if (strstr(filename, ".jpg"))  return PSTR("image/jpeg");
    else if (strstr(filename, ".ico")) return PSTR("image/x-icon");
    else if (strstr(filename, ".xml")) return PSTR("text/xml");
    else if (strstr(filename, ".pdf")) return PSTR("application/x-pdf");
    else if (strstr(filename, ".zip"))  return PSTR("application/x-zip");
    else if (strstr(filename, ".gz")) return PSTR("application/x-gzip");
    return PSTR("text/plain");
}

// 编辑页面在某些情况下很有用，但如果你只需要提供一个网页界面，你可以禁用它。
#ifdef INCLUDE_EDIT_HTM

/*
   返回由“dir”查询字符串参数指定的目录中的文件列表。
    同时展示了分块响应的使用。
   例如：/list?dir=/mydir
   返回一个JSON数组，包含目录中每个文件的名称、大小和类型（文件或目录）。
   如果目录不存在或无法打开，则返回400错误。
   如果未提供“dir”参数，则返回400错误。
   注意：此处理程序不检查路径遍历攻击，因此请确保仅允许受信任的用户访问它。
*/
void FSWebServer::handleFileList(){
    if (!webserver->hasArg("dir")) {
        return replyToCLient(BAD_REQUEST, "DIR ARG MISSING");
    }

    String path = webserver->arg("dir");
    DebugPrintln("handleFileList: " + path);
    if (path != "/" && !m_filesystem->exists(path)) {
        return replyToCLient(BAD_REQUEST, "BAD PATH");
    }

    File root = m_filesystem->open(path, "r");
    path = String();
    String output;
    output.reserve(256);
    output = "[";
    if (root.isDirectory()) {
        File file = root.openNextFile();
        while (file) {
            String filename = file.name();
            if (filename.lastIndexOf("/") > -1) {
                filename.remove(0, filename.lastIndexOf("/") + 1);
            }
            if (output != "[") {
                output += ',';
            }
            output += "{\"type\":\"";
            output += (file.isDirectory()) ? "dir" : "file";
            output += "\",\"size\":\"";
            output += file.size();
            output += "\",\"name\":\"";
            output += filename;
            output += "\"}";
            file = root.openNextFile();
        }
    }
    output += "]";
    webserver->send(200, "text/json", output);
}

/*
处理新文件的创建/重命名
    操作          | req.responseText
    ---------------+--------------------------------------------------------------
    创建文件      | 所创建文件的父级
    创建文件夹    | 所创建文件夹的父级
    重命名文件    | 源文件的父级
    移动文件      | 源文件的父级，或剩余祖先节点
    重命名文件夹  | 源文件夹的父级
    移动文件夹    | 源文件夹的父级，或剩余祖先节点
*/
void FSWebServer::handleFileCreate(){
    String path = webserver->arg("path");
    if (path.isEmpty())    {
        replyToCLient(BAD_REQUEST, PSTR("PATH ARG MISSING"));
        return;
    }
    if (path == "/") {
        replyToCLient(BAD_REQUEST, PSTR("BAD PATH"));
        return;
    }

    String src = webserver->arg("src");
    if (src.isEmpty())    {    
        DebugPrintf_P(PSTR("handleFileCreate: %s\n"), path.c_str());    //未指定来源：创建
        if (path.endsWith("/")){
            path.remove(path.length() - 1);// 创建一个文件夹            
            if (!m_filesystem->mkdir(path)) {
                replyToCLient(FS_ERROR, PSTR("MKDIR FAILED"));
                return;
            }
        }
        else  {
            File file = m_filesystem->open(path, "w");            // 创建一个文件
            if (file){
                file.write(0);
                file.close();
            } else {
                replyToCLient(FS_ERROR, PSTR("CREATE FAILED"));
                return;
            }
        }
        replyToCLient(CUSTOM, path.c_str());
    }  else {       
        if (src == "/") // 指定来源：重命名
        {
            replyToCLient(BAD_REQUEST, PSTR("BAD SRC"));
            return;
        }
        if (!m_filesystem->exists(src)) {
            replyToCLient(BAD_REQUEST, PSTR("BSRC FILE NOT FOUND"));
            return;
        }

        DebugPrintf_P(PSTR("handleFileCreate: %s from %s\n"), path.c_str(), src.c_str());
        if (path.endsWith("/")){
            path.remove(path.length() - 1);
        }
        if (src.endsWith("/")) {
            src.remove(src.length() - 1);
        }
        if (!m_filesystem->rename(src, path)) {
            replyToCLient(FS_ERROR, PSTR("RENAME FAILED"));
            return;
        }
        replyOK();
    }
}

/*
处理文件删除请求
    操作          | req.responseText
    ---------------+--------------------------------------------------------------
    删除文件      | 被删除文件的父级，或剩余的祖先级
    删除文件夹    | 被删除文件夹的父级，或剩余的祖先级
*/
void FSWebServer::handleFileDelete(){
    String path = webserver->arg(0);
    if (path.isEmpty() || path == "/")  {
        replyToCLient(BAD_REQUEST, PSTR("BAD PATH"));
        return;
    }

    DebugPrintf_P(PSTR("handleFileDelete: %s\n"), path.c_str());
    if (!m_filesystem->exists(path)){
        replyToCLient(NOT_FOUND, PSTR(FILE_NOT_FOUND));
        return;
    }
    // deleteRecursive(path);
    File root = m_filesystem->open(path, "r");
    if (!root.isDirectory())  {    // 如果是普通文件，就删除它
        root.close();
        m_filesystem->remove(path);
        replyOK();
    }  else{
        m_filesystem->rmdir(path);
        replyOK();
    }
}

/*
    该特定处理程序会从 /edit 文件夹返回 edit.htm（或其 gzip 压缩版本）。  
    若文件不存在但设置了 INCLUDE_FALLBACK_INDEX_HTM 标志，则回退到程序代码中内置的版本。  
    否则，返回包含调试信息的 404 错误页面。
*/
void FSWebServer::handleGetEdit(){
#ifdef INCLUDE_EDIT_HTM
    webserver->sendHeader(PSTR("Content-Encoding"), "gzip");
    webserver->send_P(200, "text/html", edit_htm_gz, sizeof(edit_htm_gz));
#else
    replyToCLient(NOT_FOUND, PSTR("FILE_NOT_FOUND"));
#endif
}

/*
    返回文件系统类型、状态和大小信息
    该特定处理程序会从 /status 文件夹返回 status.htm（或其 gzip 压缩版本）。  
    若文件不存在但设置了 INCLUDE_FALLBACK_INDEX_HTM 标志，则回退到程序代码中内置的版本。  
    否则，返回包含调试信息的 404 错误页面。
*/
void FSWebServer::handleStatus(){
    DebugPrintln(PSTR("handleStatus"));

    size_t totalBytes = 1024;
    size_t usedBytes = 0;

#ifdef ESP8266
    FSInfo fs_info;
    m_filesystem->info(fs_info);
    totalBytes = fs_info.totalBytes;
    usedBytes = fs_info.usedBytes;
#elif defined(ESP32)
    totalBytes = LittleFS.totalBytes();
    usedBytes = LittleFS.usedBytes();
#endif

    String json;
    json.reserve(256); // 增加了尺寸以适应SSID
    json = "{\"type\":\"Filesystem\", \"isOk\":";
    if (m_fsOK) {
        uint32_t ip = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP() : WiFi.softAPIP();
        json += PSTR("\"true\", \"totalBytes\":\"");
        json += totalBytes;
        json += PSTR("\", \"usedBytes\":\"");
        json += usedBytes;
        json += PSTR("\", \"mode\":\"");
        json += WiFi.status() == WL_CONNECTED ? "Station" : "Access Point";
        json += PSTR("\", \"ip\":\"");
        json += ip;
        json += PSTR("\", \"ssid\":\"");
        json += WiFi.SSID();
        json += "\"";
    } else{
        json += "\"false\"";
    }

    json += "}"; // 关闭JSON对象
    webserver->send(200, "application/json", json);
}
#endif // INCLUDE_EDIT_HTM