#include <Drivers/PeripheryManager.h>
#include "Commons/Globals.h"
#include "Commons/Common.h"
#include "Adafruit_SHT31.h"
#include "Adafruit_BME280.h"
#include "Adafruit_BMP280.h"
#include "Adafruit_HTU21DF.h"
#include "Adafruit_AHTX0.h"
#include "SoftwareSerial.h"
#include <DFMiniMp3.h>
#include "Melody/melody_player.h"
#include "Melody/melody_factory.h"
#include "Commons/Globals.h"
#include "Commons/Common.h"
#include "Drivers/DisplayManager.h"
#include "Drivers/MQTTManager.h"
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <LightDependentResistor.h>
#include <Drivers/MenuManager.h>
#include <Server/ServerManager.h>
#include <MedianFilterLib.h>
#include <MeanFilterLib.h>
#include <Games/GameManager.h>
#include "Drivers/Bm563RTC.h"


const int buzzerPin = 2;       // 蜂鸣器连接到GPIO2
const int baudRate = 50;       // 消息传输速率
const char *message = "HELLO"; // 要发送的消息
#define LEDC_CHANNEL 0
#define LEDC_RESOLUTION 8 // 8位分辨率
#define LEDC_TIMER LEDC_TIMER_0
#define LEDC_MODE LEDC_LOW_SPEED_MODE
#define MEDIAN_WND 7 // 中值滤波器的窗口大小为7应足以滤除大多数尖峰
#define MEAN_WND 7   // 过滤掉不需要的尖峰后，我们不再需要很多样本来计算平均值。

#define DFPLAYER_RX 23
#define DFPLAYER_TX 18
#define BUZZER_PIN 15
#define RESET_PIN 13

#ifdef awtrix2_upgrade
// WEMOS_D1_MINI32环境的引脚定义
#define LDR_PIN A0
#define BUTTON_UP_PIN D0
#define BUTTON_DOWN_PIN D8
#define BUTTON_SELECT_PIN D4

#define I2C_SCL_PIN D1
#define I2C_SDA_PIN D3
#elif ESP32_S3
#define BATTERY_PIN 4
#define BUZZER_PIN 5
#define LDR_PIN 6
#define BUTTON_UP_PIN 7
#define BUTTON_DOWN_PIN 8
#define BUTTON_SELECT_PIN 10
#define I2C_SCL_PIN 10
#define I2C_SDA_PIN 11
#else
// ULANZI环境引脚图
#define LDR_PIN 35
#define BUTTON_UP_PIN 26
#define BUTTON_DOWN_PIN 14
#define BUTTON_SELECT_PIN 27
#define I2C_SCL_PIN 22
#define I2C_SDA_PIN 21
#endif

Adafruit_BME280 bme280;
Adafruit_BMP280 bmp280;
Adafruit_HTU21DF htu21df;
Adafruit_SHT31 sht31;
Adafruit_AHTX0 aht10;

#ifdef awtrix2_upgrade
#define USED_PHOTOCELL LightDependentResistor::GL5528
#define PHOTOCELL_SERIES_RESISTOR 1000
#else
#define USED_PHOTOCELL LightDependentResistor::GL5516
#define PHOTOCELL_SERIES_RESISTOR 10000
#endif

class Mp3Notify
{
};
SoftwareSerial mySoftwareSerial(DFPLAYER_RX, DFPLAYER_TX); // RX, TX
DFMiniMp3<SoftwareSerial, Mp3Notify> dfmp3(mySoftwareSerial);

MelodyPlayer player(BUZZER_PIN, 1, LOW);

EasyButton button_left(BUTTON_UP_PIN);
EasyButton button_right(BUTTON_DOWN_PIN);
EasyButton button_select(BUTTON_SELECT_PIN);
EasyButton button_reset(RESET_PIN);

LightDependentResistor photocell(LDR_PIN,
                                 PHOTOCELL_SERIES_RESISTOR,
                                 USED_PHOTOCELL,
                                 10,
                                 10);

int readIndex = 0;
int sampleIndex = 0;
unsigned long previousMillis_TempHum = 0;
unsigned long previousMillis_LDR = 0;
const unsigned long interval_TempHum = 10000;
const unsigned long interval_LDR = 100;
int total = 0;
unsigned long startTime;

MedianFilter<uint16_t> medianFilterLDR(MEDIAN_WND);
MeanFilter<uint16_t> meanFilterLDR(MEAN_WND);

float brightnessPercent = 0.0;

PeripheryManager_::PeripheryManager_()
{
    this->buttonL = &button_left;
    this->buttonR = &button_right;
    this->buttonS = &button_select;
    this->buttonRST = &button_reset;
}

// 实例化单例实例的获取器
PeripheryManager_ &PeripheryManager_::getInstance()
{
    static PeripheryManager_ instance;
    return instance;
}

// 初始化全局共享实例
PeripheryManager_ &PeripheryManager = PeripheryManager.getInstance();

void left_button_pressed()
{
    if (!BLOCK_NAVIGATION)
    {
        if (DFPLAYER_ACTIVE)
            PeripheryManager.playFromFile(DFMINI_MP3_CLICK);

        DisplayManager.leftButton();
        MenuManager.leftButton();
        if (DEBUG_MODE)
            DEBUG_PRINTLN(F("左键点击"));
    }
    else
    {
        if (DEBUG_MODE)
            DEBUG_PRINTLN(F("左键点击但被阻止"));
    }
}

void right_button_pressed()
{
    if (!BLOCK_NAVIGATION)
    {
        if (DFPLAYER_ACTIVE)
            PeripheryManager.playFromFile(DFMINI_MP3_CLICK);

        DisplayManager.rightButton();
        MenuManager.rightButton();
        if (DEBUG_MODE)
            DEBUG_PRINTLN(F("右键点击"));
    }
    else
    {
        if (DEBUG_MODE)
            DEBUG_PRINTLN(F("右键已点击但被阻止"));
    }
}

void select_button_pressed()
{
    if (!BLOCK_NAVIGATION)
    {
        if (DFPLAYER_ACTIVE)
            PeripheryManager.playFromFile(DFMINI_MP3_CLICK);

        DisplayManager.selectButton();
        MenuManager.selectButton();
        if (DEBUG_MODE)
            DEBUG_PRINTLN(F("选择按钮被点击"));
    }
    else
    {
        if (DEBUG_MODE)
            DEBUG_PRINTLN(F("选择按钮已点击但被阻止"));
    }
}

void reset_button_pressed_long()
{
    ServerManager.erase();
    ESP.restart();
}

void select_button_pressed_long()
{
    if (DFPLAYER_ACTIVE)
        PeripheryManager.playFromFile(DFMINI_MP3_CLICK);
    if (AP_MODE)
    {
        ++MATRIX_LAYOUT;
        if (MATRIX_LAYOUT  > 15)
            MATRIX_LAYOUT = 0;
        saveSettings();
        ESP.restart();
    }
    else if (!BLOCK_NAVIGATION)
    {
        MenuManager.selectButtonLong();
        DisplayManager.selectButtonLong();
        if (DEBUG_MODE)
            DEBUG_PRINTLN(F("长按选择按钮"));
    }
}

void select_button_double()
{
    if (DEBUG_MODE)
        DEBUG_PRINTLN(F("选择按钮被双击"));
    if (!BLOCK_NAVIGATION)
    {
        if (DFPLAYER_ACTIVE)
            PeripheryManager.playFromFile(DFMINI_MP3_CLICK);

        if (MATRIX_OFF)
        {
            DisplayManager.setPower(true);
        }
        else
        {
            DisplayManager.setPower(false);
        }
    }
}

void PeripheryManager_::playBootSound()
{
    if (DEBUG_MODE)
        DEBUG_PRINTLN(F("播放启动音效"));
    if (!SOUND_ACTIVE)
    {
        if (DEBUG_MODE)
            DEBUG_PRINTLN(F("声音输出已禁用"));
        return;
    }

    if (BOOT_SOUND == "")
    {
        if (DFPLAYER_ACTIVE)
        {
            playFromFile(DFMINI_MP3_BOOT);
        }
        else
        {
            const int nNotes = 6;
            String notes[nNotes] = {"E5", "C5", "G4", "E4", "G4", "C5"};
            const int timeUnit = 150;
            Melody melody = MelodyFactory.load("Bootsound", timeUnit, notes, nNotes);
            player.playAsync(melody);
        }
    }
    else
    {
        playFromFile(BOOT_SOUND);
    }
}

void PeripheryManager_::stopSound()
{
    if (DFPLAYER_ACTIVE)
    {
        dfmp3.stopAdvertisement();
        delay(50);
        dfmp3.stop();
    }
    else
    {
        player.stop();
    }
}

void PeripheryManager_::setVolume(uint8_t vol)
{
    if (DFPLAYER_ACTIVE)
    {
        uint8_t curVolume = dfmp3.getVolume(); // 需要阅读音量才能工作。不知道为什么！ :(
        dfmp3.setVolume(vol);
        delay(50);
    }
    else
    {
        int scaledVol = (vol * 255) / 30;
        player.setVolume(scaledVol);
    }
}

bool PeripheryManager_::parseSound(const char *json)
{
    StaticJsonDocument<128> doc;
    DeserializationError error = deserializeJson(doc, json);
    if (error)
    {
        return playFromFile(String(json));
    }
    if (doc.containsKey("sound"))
    {
        return playFromFile(doc["sound"].as<String>());
    }
    return false;
}

const char *PeripheryManager_::playRTTTLString(String rtttl)
{
    if (!DFPLAYER_ACTIVE && SOUND_ACTIVE)
    {
        static char melodyName[64];
        Melody melody = MelodyFactory.loadRtttlString(rtttl.c_str());
        player.playAsync(melody);
        strncpy(melodyName, melody.getTitle().c_str(), sizeof(melodyName));
        melodyName[sizeof(melodyName) - 1] = '\0';
        return melodyName;
    }
    return nullptr; // DFPlayer不支持RTTTL
}

const char *PeripheryManager_::playFromFile(String file)
{
    if (!SOUND_ACTIVE)
        return "";

    if (DFPLAYER_ACTIVE)
    {
        if (DEBUG_MODE)
            DEBUG_PRINTLN(F("Playing MP3 file"));
        if (!DFPLAYER_ACTIVE)
            return NULL;
        dfmp3.stop();
        delay(50);
        dfmp3.playMp3FolderTrack(file.toInt());

        return file.c_str();
    }
    else
    {
        if (DEBUG_MODE)
            DEBUG_PRINTLN(F("Playing RTTTL sound file"));
        if (LittleFS.exists("/MELODIES/" + String(file) + ".txt"))
        {
            static char melodyName[64];
            Melody melody = MelodyFactory.loadRtttlFile("/MELODIES/" + String(file) + ".txt");
            player.playAsync(melody);
            strncpy(melodyName, melody.getTitle().c_str(), sizeof(melodyName));
            melodyName[sizeof(melodyName) - 1] = '\0';
            return melodyName;
        }
        else
        {
            return NULL;
        }
    }
}

bool PeripheryManager_::isPlaying()
{
    if (DFPLAYER_ACTIVE)
    {
        if ((dfmp3.getStatus() & 0xff) == 0x01) // 0x01 = DfMp3_状态_播放中
            return true;
        else
            return false;
    }
    else
    {
        return player.isPlaying();
    }
}

void PeripheryManager_::setup()
{
    if (DEBUG_MODE)
        DEBUG_PRINTLN(F("设置外围设备"));
    startTime = millis();
    pinMode(LDR_PIN, INPUT);
    pinMode(RESET_PIN, INPUT);
    if (DFPLAYER_ACTIVE)
    {
        dfmp3.begin();
        delay(100);
        setVolume(SOUND_VOLUME);
    }
    button_left.begin();
    button_right.begin();
    button_select.begin();
    button_reset.begin();

    if ((ROTATE_SCREEN && !SWAP_BUTTONS) || (!ROTATE_SCREEN && SWAP_BUTTONS))
    {
        Serial.println("按钮旋转");
        button_left.onPressed(right_button_pressed);
        button_right.onPressed(left_button_pressed);
    }
    else
    {
        button_left.onPressed(left_button_pressed);
        button_right.onPressed(right_button_pressed);
    }

    button_select.onPressed(select_button_pressed);
    button_select.onPressedFor(1000, select_button_pressed_long);
    button_select.onSequence(2, 300, select_button_double);

#ifdef ULANZI
    button_reset.onPressedFor(5000, reset_button_pressed_long);
#endif

    ScanI2C();
    bmc8563RTC.init();  
    if (initSensors()){
        if(readSensorData()){
            printSensorData();
        }        
    }

#ifdef awtrix2_upgrade
    dfmp3.begin();
#else

#endif
    if (!LDR_ON_GROUND)
        photocell.setPhotocellPositionOnGround(false);
}

void PeripheryManager_::tick()
{
    if (!MenuManager.inMenu)
    {
        if (ROTATE_SCREEN)
        {
            MQTTManager.sendButton(2, button_left.read());
            ServerManager.sendButton(2, button_left.read());
            MQTTManager.sendButton(0, button_right.read());
            ServerManager.sendButton(0, button_right.read());
        }
        else
        {
            MQTTManager.sendButton(0, button_left.read());
            MQTTManager.sendButton(2, button_right.read());
            ServerManager.sendButton(0, button_left.read());
            ServerManager.sendButton(2, button_right.read());
        }

        MQTTManager.sendButton(1, button_select.read());
        ServerManager.sendButton(1, button_select.read());
    }
    else
    {
        button_left.read();
        button_select.read();
        button_right.read();
    }

    button_reset.read();

    unsigned long currentMillis_TempHum = millis();
    if (currentMillis_TempHum - previousMillis_TempHum >= interval_TempHum)
    {
        previousMillis_TempHum = currentMillis_TempHum;
        SENSORS_STABLE = true;
        if (SENSOR_READING)
        {
            switch (TEMP_SENSOR_TYPE)
            {
            case TEMP_SENSOR_TYPE_BME280:
                CURRENT_TEMP = bme280.readTemperature();
                CURRENT_HUM = bme280.readHumidity();
                break;
            case TEMP_SENSOR_TYPE_BMP280:
                CURRENT_TEMP = bmp280.readTemperature();
                CURRENT_HUM = 0;
                break;
            case TEMP_SENSOR_TYPE_HTU21DF:
                CURRENT_TEMP = htu21df.readTemperature();
                CURRENT_HUM = htu21df.readHumidity();
                break;
            case TEMP_SENSOR_TYPE_SHT31:
                sht31.readBoth(&CURRENT_TEMP, &CURRENT_HUM);
                break;
            default:
                CURRENT_TEMP = 0;
                CURRENT_HUM = 0;
                break;
            }

            CURRENT_TEMP += TEMP_OFFSET;
            CURRENT_HUM += HUM_OFFSET;
        }
        else
        {
            SENSORS_STABLE = true;
        }
    }

    unsigned long currentMillis_LDR = millis();
    if (currentMillis_LDR - previousMillis_LDR >= interval_LDR)
    {
        previousMillis_LDR = currentMillis_LDR;

        uint16_t LDRVALUE = analogRead(LDR_PIN);
        if (LDR_ON_GROUND)
            LDRVALUE = 1023.0 - LDRVALUE;
        // Send LDR values through median filter to get rid of the remaining spikes and then calculate the average
        LDR_RAW = meanFilterLDR.AddValue(medianFilterLDR.AddValue(LDRVALUE));
        CURRENT_LUX = (roundf(photocell.getSmoothedLux() * 1000) / 1000);
        if (AUTO_BRIGHTNESS && !MATRIX_OFF)
        {
            brightnessPercent = (LDR_RAW * LDR_FACTOR) / 1023.0 * 100.0;
            brightnessPercent = pow(brightnessPercent, LDR_GAMMA) / pow(100.0, LDR_GAMMA - 1);
            BRIGHTNESS = map(brightnessPercent, 0, 100, MIN_BRIGHTNESS, MAX_BRIGHTNESS);
            DisplayManager.setBrightness(BRIGHTNESS);
        }
    }
}

unsigned long long PeripheryManager_::readUptime()
{
    static unsigned long lastTime = 0;
    static unsigned long long totalElapsed = 0;

    unsigned long currentTime = millis();
    if (currentTime < lastTime)
    {
        // millis() overflow
        totalElapsed += 4294967295UL - lastTime + currentTime + 1;
    }
    else
    {
        totalElapsed += currentTime - lastTime;
    }
    lastTime = currentTime;

    unsigned long long uptimeSeconds = totalElapsed / 1000;
    return uptimeSeconds;
}

void PeripheryManager_::r2d2(const char *msg)
{
#ifdef ULANZI
    for (int i = 0; msg[i] != '\0'; i++)
    {
        char c = msg[i];
        tone(BUZZER_PIN, (c - 'A' + 1) * 50);
        delay(baudRate + 10);
    }
    noTone(BUZZER_PIN);
#endif
}

/**
 * @brief 初始化并检测可用的温度传感器
 *
 * 该函数依次尝试初始化多种温度传感器（BME280、BMP280、HTU21DF、SHT31、AHT10）,
 * 并设置相应的传感器类型标识和名称。支持部分传感器的双地址检测。
 *
 * @return bool 返回true表示成功检测到传感器,false表示未找到可用传感器
 */
bool PeripheryManager_::initSensors(){
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

    // BME280 检测（支持双地址）
    if (bme280.begin(BME280_ADDRESS) || bme280.begin(BME280_ADDRESS_ALTERNATE)) {
        TEMP_SENSOR_TYPE = TEMP_SENSOR_TYPE_BME280;
        SENSOR_TYPE = "BME280";
        if (DEBUG_MODE) DEBUG_PRINTLN(F("✅ 检测到 BME280"));
        return true;
    }

    // BMP280 检测（支持双地址）
    if (bmp280.begin(BMP280_ADDRESS) || bmp280.begin(BMP280_ADDRESS_ALT)) {
        TEMP_SENSOR_TYPE = TEMP_SENSOR_TYPE_BMP280;
        SENSOR_TYPE = "BMP280";
        if (DEBUG_MODE) DEBUG_PRINTLN(F("✅ 检测到 BMP280"));
        return true;
    }

    // HTU21DF 检测
    if (htu21df.begin()) {
        TEMP_SENSOR_TYPE = TEMP_SENSOR_TYPE_HTU21DF;
        SENSOR_TYPE = "HTU21DF";
        if (DEBUG_MODE) DEBUG_PRINTLN(F("✅ 检测到 HTU21DF"));
        return true;
    }

    // SHT31 检测（强制指定地址）
    if (sht31.begin(0x44)) {
        TEMP_SENSOR_TYPE = TEMP_SENSOR_TYPE_SHT31;
        SENSOR_TYPE = "SHT31";
        if (DEBUG_MODE) DEBUG_PRINTLN(F("✅ 检测到 SHT31"));
        return true;
    }

    // AHT10 检测
    if (aht10.begin()) {
        TEMP_SENSOR_TYPE = TEMP_SENSOR_TYPE_AHT10;
        SENSOR_TYPE = "AHT10";
        if (DEBUG_MODE) DEBUG_PRINTLN(F("✅ 检测到 AHT10"));
        return true;
    }

    // 所有检测失败
    if (DEBUG_MODE) DEBUG_PRINTLN(F("❌ 未找到温度传感器"));
    TEMP_SENSOR_TYPE = TEMP_SENSOR_TYPE_NONE;
    return false;
}

/**
 * @brief 读取传感器数据并更新当前环境参数
 *
 * 根据配置的温度传感器类型读取温度、湿度和气压数据,并进行校准处理。
 * 如果传感器读取失败,则将所有参数重置为0。
 *
 * @return bool 返回true表示执行完成（无论是否成功读取数据）
 *
 * @note 1. 会根据TEMP_SENSOR_TYPE选择对应的传感器驱动
 *       2. 成功读取后会应用TEMP_OFFSET和HUM_OFFSET校准值
 *       3. 读取失败时会清零所有环境参数
 */
bool PeripheryManager_::readSensorData(){
    if (!SENSOR_READING)
    {
        SENSORS_STABLE = true;
        return false;
    }

    bool success = false;

    switch (TEMP_SENSOR_TYPE) {
    case TEMP_SENSOR_TYPE_BME280:
        CURRENT_TEMP = bme280.readTemperature();
        CURRENT_HUM = bme280.readHumidity();
        CURRENT_PRESSURE = bmp280.readPressure() / 100.0F; // 气压（单位：hPa）
        success = !isnan(CURRENT_TEMP) && !isnan(CURRENT_HUM) && !isnan(CURRENT_PRESSURE);
        break;
    case TEMP_SENSOR_TYPE_BMP280:
        CURRENT_TEMP = bmp280.readTemperature();
        CURRENT_PRESSURE = bmp280.readPressure() / 100.0F; // 气压（单位：hPa）
        CURRENT_HUM = 0;
        success = !isnan(CURRENT_TEMP) && !isnan(CURRENT_PRESSURE);
        break;
    case TEMP_SENSOR_TYPE_HTU21DF:
        CURRENT_TEMP = htu21df.readTemperature();
        CURRENT_HUM = htu21df.readHumidity();
        success = !isnan(CURRENT_TEMP) && !isnan(CURRENT_HUM);
        break;
    case TEMP_SENSOR_TYPE_SHT31:
        success = sht31.readBoth(&CURRENT_TEMP, &CURRENT_HUM);
        break;
    case TEMP_SENSOR_TYPE_AHT10:
        sensors_event_t humidity, temp;
        if(aht10.getEvent(&humidity, &temp)){
            CURRENT_TEMP = temp.temperature;
            CURRENT_HUM = humidity.relative_humidity;
            success = true;
        }
        break;
    default:
        success = false;
        break;
    }

    if (success) {
        // 应用校准偏移
        CURRENT_TEMP += TEMP_OFFSET;
        CURRENT_HUM += HUM_OFFSET;
    } else {
        // 读取失败时重置为0
        CURRENT_TEMP = 0;
        CURRENT_HUM = 0;
        CURRENT_PRESSURE = 0;
    }
    
    return true;
}


/**
 * @brief 打印传感器数据到调试输出和大彩屏
 *
 * 该函数检查当前温度、湿度和气压数据,若数据有效则：
 * 1. 在调试模式下打印格式化后的传感器数据
 * 2. 生成大彩屏显示指令并输出
 * 若无有效数据,则在调试模式下输出提示信息并清空大彩屏显示
 *
 * @note 仅在DEBUG_MODE启用时输出调试信息
 */
void PeripheryManager_::printSensorData(){
    char message[128] = {0};
    char dwinMessage[128] = {0};

    if (CURRENT_TEMP != 0)  {
        snprintf(message, sizeof(message), "温度 : %.1f°C ", CURRENT_TEMP);
        snprintf(dwinMessage, sizeof(dwinMessage), "t0.txt=\"%.1f\"", CURRENT_TEMP);
    }
    if (CURRENT_HUM != 0)  {
        char temp[64];
        snprintf(temp, sizeof(temp), "湿度: %.1f%%", CURRENT_HUM);
        strcat(message, temp);
        snprintf(temp, sizeof(temp), "t1.txt=\"%.1f\"", CURRENT_HUM);
        strcat(dwinMessage, temp);
    }
    if (CURRENT_PRESSURE != 0)  {
        char temp[64];
        snprintf(temp, sizeof(temp), "  气压: %.1f hPa", CURRENT_PRESSURE);
        strcat(message, temp);
        snprintf(temp, sizeof(temp), "t2.txt=\"%.1f\"", CURRENT_PRESSURE);
        strcat(dwinMessage, temp);
    }

    // 输出调试信息
    if (CURRENT_TEMP != 0 || CURRENT_HUM != 0 || CURRENT_PRESSURE != 0) {
        if (DEBUG_MODE) {
            char buffer[256];
            snprintf(buffer, sizeof(buffer), "读取到的数据：%s", message);
            DEBUG_PRINTLN(buffer);
            
            snprintf(buffer, sizeof(buffer), "大彩指令: %s", dwinMessage);
            DEBUG_PRINTLN(buffer);
        }
    } else {
        if (DEBUG_MODE) {
            DEBUG_PRINTLN("没有读取到数据");
            // 大彩屏清空显示
            Serial.println("t0.txt=\"--\" t1.txt=\"--\" t2.txt=\"--\" \n"); 
        }
    }
}