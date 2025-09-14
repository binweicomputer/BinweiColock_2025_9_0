#pragma once
#include <Arduino.h>
#include <FastLED.h>
#include "System/effects.h"

#ifdef awtrix2_upgrade
#define MATRIX_PIN D2
#else
#define MATRIX_PIN 32
#endif

#define MATRIX_WIDTH 32
#define MATRIX_HEIGHT 8
#define MATRIX_TILE_WIDTH 8
#define MATRIX_TILE_HEIGHT 8
#define MATRIX_TILE_H 4
#define MATRIX_TILE_V 1

//I2C引脚 （如多数开发板默认SDA=21/SCL=22)
#define I2C_SDA 21
#define I2C_SCL 22
extern const uint32_t I2C_FREQ ;

// ====================================================================
// 1. BM8563 RTC 时钟模块
// ====================================================================
#define BM8563_I2C_SDA 21  //17
#define BM8563_I2C_SCL 22  //16

extern struct tm bm8563Time;   
extern bool BM8563Init ;

// ====================================================================
// 2. 网络配置
// ====================================================================
extern const char *uniqueID;
extern const char *VERSION;
extern IPAddress local_IP;
extern IPAddress gateway;
extern IPAddress subnet;
extern IPAddress primaryDNS;
extern IPAddress secondaryDNS;
extern String MQTT_HOST;
extern uint16_t MQTT_PORT;
extern String MQTT_USER;
extern String MQTT_PASS;
extern String MQTT_PREFIX;
extern bool IO_BROKER;
extern bool NET_STATIC;
extern String NET_IP;
extern String NET_GW;
extern String NET_SN;
extern String NET_PDNS;
extern String NET_SDNS;
extern String HOSTNAME;
extern int WEB_PORT;

// ====================================================================
// 3. 显示设置
// ====================================================================
extern bool SHOW_TIME;
extern bool SHOW_DATE;
extern bool SHOW_WEATHER;
extern bool SHOW_TEMP;
extern bool SHOW_HUM;
extern bool SHOW_SECONDS;
extern bool SHOW_WEEKDAY;
extern int8_t TRANS_EFFECT;
extern long TIME_PER_APP;
extern uint8_t MATRIX_FPS;
extern int TIME_PER_TRANSITION;
extern bool AUTO_TRANSITION;
extern bool UPPERCASE_LETTERS;
extern bool MATRIX_OFF;
extern uint32_t TEXTCOLOR_888;
extern bool MIRROR_DISPLAY;
extern uint8_t MATRIX_LAYOUT;
extern String TEXTCOLOR;
extern uint8_t SCROLL_SPEED;
extern int BACKGROUND_EFFECT;
extern uint32_t CALENDAR_HEADER_COLOR;
extern uint32_t CALENDAR_TEXT_COLOR;
extern uint32_t CALENDAR_BODY_COLOR;
extern uint32_t TIME_COLOR;
extern uint32_t DATE_COLOR;
extern uint32_t TEMP_COLOR;
extern uint32_t HUM_COLOR;
extern bool ROTATE_SCREEN;
extern OverlayEffect GLOBAL_OVERLAY;

// ====================================================================
// 4. 亮度控制
// ====================================================================
extern int BRIGHTNESS;
extern int BRIGHTNESS_PERCENT;
extern bool AUTO_BRIGHTNESS;
extern uint16_t LDR_RAW;
extern float CURRENT_LUX;
extern uint8_t MIN_BRIGHTNESS;
extern uint8_t MAX_BRIGHTNESS;
extern float LDR_GAMMA; 
extern float LDR_FACTOR;
extern bool LDR_ON_GROUND;
extern double movementFactor;
extern float GAMMA;

// ====================================================================
// 5. 传感器设置
// ====================================================================
extern float CURRENT_TEMP;
extern float CURRENT_HUM;
extern float CURRENT_PRESSURE;
extern bool IS_CELSIUS;
extern String SENSOR_TYPE;            // 传感器类型 
#define TEMP_SENSOR_TYPE_NONE 0
#define TEMP_SENSOR_TYPE_BME280 1
#define TEMP_SENSOR_TYPE_HTU21DF 2
#define TEMP_SENSOR_TYPE_BMP280 3
#define TEMP_SENSOR_TYPE_SHT31 4
#define TEMP_SENSOR_TYPE_AHT10 5      // AHT10传感器
extern uint8_t TEMP_SENSOR_TYPE;
extern float TEMP_OFFSET;
extern float HUM_OFFSET;
extern int TEMP_DECIMAL_PLACES;
extern bool SENSOR_READING;
extern bool SENSORS_STABLE;

// ====================================================================
// 6. 音频设置
// ====================================================================
extern bool SOUND_ACTIVE;
extern String BOOT_SOUND;
extern uint8_t SOUND_VOLUME;
extern bool DFPLAYER_ACTIVE;
extern bool BUZ_VOL;

// ====================================================================
// 7. 系统设置
// ====================================================================
extern String CURRENT_APP;
extern bool UPDATE_AVAILABLE;
extern bool UPDATE_CHECK;
extern long RECEIVED_MESSAGES;
extern CRGB COLOR_CORRECTION;
extern CRGB COLOR_TEMPERATURE;
extern uint32_t WDC_ACTIVE;
extern uint32_t WDC_INACTIVE;
extern bool DEBUG_MODE;
extern bool AP_MODE;
extern uint32_t AP_TIMEOUT;
extern bool BLOCK_NAVIGATION;
extern long STATS_INTERVAL;

// ====================================================================
// 8. 家庭自动化集成
// ====================================================================
extern bool HA_DISCOVERY;
extern String HA_PREFIX;

// ====================================================================
// 9. 用户界面设置
// ====================================================================
extern bool NEWYEAR;
extern bool SWAP_BUTTONS;
extern String BUTTON_CALLBACK;
extern bool GAME_ACTIVE;

// ====================================================================
// 10. 认证设置
// ====================================================================
extern String AUTH_USER;
extern String AUTH_PASS;

// ====================================================================
// 11. 特殊模式
// ====================================================================
extern bool ARTNET_MODE;
extern bool MOODLIGHT_MODE;

// ====================================================================
// 12. 时间和日期设置
// ====================================================================
extern String NTPSERVER;             // NTP服务器
extern String NTP_TZ;                 // 时区
extern const char *posixTZ;                 // 时区
extern bool use24format;              // 24小时制
extern String TIME_FORMAT;            // 时间格式
extern String DATE_FORMAT;            // 日期格式
extern bool START_ON_MONDAY;          // 周一启动
extern uint8_t TIME_MODE;             // 时间模式


