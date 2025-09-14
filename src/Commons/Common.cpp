#include "Commons/Common.h"

// ====================================================================
// 1. BM8563 RTC 时钟模块
// ====================================================================
const uint32_t I2C_FREQ = 100000; 
bool BM8563Init = false;              // BM8563初始化状态 

// ====================================================================
// 2. 网络配置
// ====================================================================
const char *uniqueID;
IPAddress local_IP;
IPAddress gateway;
IPAddress subnet;
IPAddress primaryDNS;
IPAddress secondaryDNS;
const char *VERSION = "0.98";
String MQTT_HOST = "";
uint16_t MQTT_PORT = 1883;
String MQTT_USER;
String MQTT_PASS;
String MQTT_PREFIX;
bool IO_BROKER = false;
bool NET_STATIC = false;
String NET_IP = "192.168.178.10";
String NET_GW = "192.168.178.1";
String NET_SN = "255.255.255.0";
String NET_PDNS = "8.8.8.8";
String NET_SDNS = "1.1.1.1";
String HOSTNAME = "";
int WEB_PORT = 80;

// ====================================================================
// 3. 显示设置
// ====================================================================
bool SHOW_TIME = true;
bool SHOW_DATE = true;
bool SHOW_WEATHER = true;
bool SHOW_TEMP = true;
bool SHOW_HUM = true;
bool SHOW_SECONDS = true;
bool SHOW_WEEKDAY = true;
long TIME_PER_APP = 7000;
uint8_t MATRIX_FPS = 42;
int TIME_PER_TRANSITION = 400;
int8_t TRANS_EFFECT = 1;
bool AUTO_TRANSITION = false;
bool UPPERCASE_LETTERS = true;
bool MATRIX_OFF;
bool MIRROR_DISPLAY = false;
uint32_t TEXTCOLOR_888 = 0xFFFFFF;
uint8_t MATRIX_LAYOUT = 8;
uint8_t SCROLL_SPEED = 100;
int BACKGROUND_EFFECT = -1;
uint32_t CALENDAR_HEADER_COLOR = 0xFF0000;
uint32_t CALENDAR_TEXT_COLOR = 0x000000;
uint32_t CALENDAR_BODY_COLOR = 0xFFFFFF;
uint32_t TIME_COLOR = 0;
uint32_t DATE_COLOR = 0;
uint32_t TEMP_COLOR = 0;
uint32_t HUM_COLOR = 0;
bool ROTATE_SCREEN = false;
OverlayEffect GLOBAL_OVERLAY = Effect_NONE;

// ====================================================================
// 4. 亮度控制
// ====================================================================
int BRIGHTNESS = 120;
int BRIGHTNESS_PERCENT;
bool AUTO_BRIGHTNESS = true;
uint16_t LDR_RAW;
uint8_t MIN_BRIGHTNESS = 2;
uint8_t MAX_BRIGHTNESS = 160;
float CURRENT_LUX;
double movementFactor = 0.5;
float GAMMA = 0;
bool LDR_ON_GROUND = false;
float LDR_GAMMA = 3.0;
float LDR_FACTOR = 1.0;

// ====================================================================
// 5. 传感器设置
// ====================================================================
String CURRENT_APP;
float CURRENT_TEMP;
bool IS_CELSIUS;
uint8_t TEMP_SENSOR_TYPE = TEMP_SENSOR_TYPE_NONE;
String SENSOR_TYPE = "未知";          // 传感器类型
float CURRENT_HUM;
float CURRENT_PRESSURE;               // 当前气压
#ifdef awtrix2_upgrade
float TEMP_OFFSET;
#else
float TEMP_OFFSET = -9;
#endif
float HUM_OFFSET;
int TEMP_DECIMAL_PLACES = 0;
bool SENSOR_READING = true;
bool SENSORS_STABLE = false;

// ====================================================================
// 6. 音频设置
// ====================================================================
bool SOUND_ACTIVE;
String BOOT_SOUND = "";
uint8_t SOUND_VOLUME = 30;
bool DFPLAYER_ACTIVE = false;
bool BUZ_VOL = false;

// ====================================================================
// 7. 系统设置
// ====================================================================
bool UPDATE_AVAILABLE = false;
long RECEIVED_MESSAGES;
CRGB COLOR_CORRECTION;
CRGB COLOR_TEMPERATURE;
uint32_t WDC_ACTIVE;
uint32_t WDC_INACTIVE;
bool BLOCK_NAVIGATION = false;
bool UPDATE_CHECK = false;
bool AP_MODE;
uint32_t AP_TIMEOUT = 30000;
long STATS_INTERVAL = 10000;
bool DEBUG_MODE = true;

// ====================================================================
// 8. 家庭自动化集成
// ====================================================================
bool HA_DISCOVERY = false;
String HA_PREFIX = "homeassistant";

// ====================================================================
// 9. 用户界面设置
// ====================================================================
bool NEWYEAR = false;
bool SWAP_BUTTONS = false;
String BUTTON_CALLBACK = "";
bool GAME_ACTIVE = false;

// ====================================================================
// 10. 认证设置
// ====================================================================
String AUTH_USER = "";
String AUTH_PASS = "awtrix";

// ====================================================================
// 11. 特殊模式
// ====================================================================
bool ARTNET_MODE;
bool MOODLIGHT_MODE;

// ====================================================================
// 12. 时间和日期设置
// ====================================================================
String NTPSERVER = "ntp.aliyun.com"; // NTP服务器
String NTP_TZ = "Asia/Shanghai";      // 时区
const char* posixTZ = "CST-8";        // 时区
bool use24format = true;              // 24小时制
String TIME_FORMAT = "%H:%M:%S";      // 时间格式
String DATE_FORMAT = "%Y.%m.%d";      // 日期格式
bool START_ON_MONDAY;                 // 周一启动
uint8_t TIME_MODE = 1;                // 时间模式