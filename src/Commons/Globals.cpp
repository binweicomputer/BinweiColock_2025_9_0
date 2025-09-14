#include "Commons/Globals.h"
#include "Commons/Common.h"
#include "Preferences.h"
#include <WiFi.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include "System/effects.h"

Preferences Settings;

char *getID()
{
    uint8_t mac[6];
    WiFi.macAddress(mac);
    char *macStr = new char[24];
    snprintf(macStr, 24, "awtrix_%02x%02x%02x", mac[3], mac[4], mac[5]);
    return macStr;
}

/**
 * @brief 扫描I2C总线上的设备
 *
 * 该函数会扫描I2C总线(地址范围0x03~0x77)上的所有设备，
 * 并输出发现的设备数量及地址信息。
 *
 * @note 仅在DEBUG_MODE启用时输出详细扫描信息
 * @note 每次扫描后会有10ms的延迟以确保总线稳定
 *
 * @return void
 */
void ScanI2C(){
    if (DEBUG_MODE)
      DEBUG_PRINTLN(F("搜索I2C设备..."));
  
    Wire.begin(I2C_SDA, I2C_SCL); // 显式指定引脚
    Wire.setClock(I2C_FREQ);      // 设置I2C频率
  
    byte error, address;
    int nDevices = 0;
  
    for (address = 0x03; address < 0x78; address++) {
      Wire.beginTransmission(address);
      error = Wire.endTransmission();
  
      if (error == 0) {
        if (DEBUG_MODE)
          DEBUG_PRINTF("发现I2C设备于地址 0x%02X !\n", address);
        nDevices++;
      } else if (error == 4) {
        if (DEBUG_MODE)
          DEBUG_PRINTF("在地址 0x%02X 发生未知错误\n", address);
      }
      delay(10); // 在每次扫描后增加延迟
    }
  
    if (DEBUG_MODE) {
      if (nDevices == 0)
        {DEBUG_PRINTLN(F("未发现I2C设备\n"));}
      else
        {DEBUG_PRINTLN(F("完成I2C扫描\n"));}
    }
}

  void startLittleFS()
  {
      if (DEBUG_MODE)
          DEBUG_PRINTLN(F("开始文件系统..."));
      if (LittleFS.begin())
      {
          if (LittleFS.exists("/config.json"))
          {
              LittleFS.rename("/config.json", "/DoNotTouch.json");
          }
  
  #ifdef ULANZI
          LittleFS.mkdir("/MELODIES");
  #endif
          LittleFS.mkdir("/ICONS");
          LittleFS.mkdir("/PALETTES");
          LittleFS.mkdir("/CUSTOMAPPS");
          if (DEBUG_MODE)
              DEBUG_PRINTLN(F("文件系统已启动"));
      }
      else
      {
          if (DEBUG_MODE)
              DEBUG_PRINTLN(F("文件系统损坏。正在格式化..."));
          LittleFS.format();
          ESP.restart();
      }
  }
  
  void loadDevSettings()
  {
      if (DEBUG_MODE)
          DEBUG_PRINTLN("正在加载开发设置");
      if (LittleFS.exists("/dev.json"))
      {
          File file = LittleFS.open("/dev.json", "r");
          DynamicJsonDocument doc(1024);
          DeserializationError error = deserializeJson(doc, file);
          if (error)
          {
              if (DEBUG_MODE)
                  DEBUG_PRINTLN(F("无法读取开发设置"));
              return;
          }
  
          if (DEBUG_MODE)
              DEBUG_PRINTF("%i 发现开发者设置", doc.size());
  
          if (doc.containsKey("bootsound"))
          {
              BOOT_SOUND = doc["bootsound"].as<String>();
          }
  
          if (doc.containsKey("sensor_reading"))
          {
              SENSOR_READING = doc["sensor_reading"].as<bool>();
          }
  
          if (doc.containsKey("dfplayer"))
          {
              DFPLAYER_ACTIVE = doc["dfplayer"].as<bool>();
          }
  
          if (doc.containsKey("matrix"))
          {
              MATRIX_LAYOUT = doc["matrix"];
          }
  
          if (doc.containsKey("mirror_screen"))
          {
              MIRROR_DISPLAY = doc["mirror_screen"].as<bool>();
          }
  
          if (doc.containsKey("temp_offset"))
          {
              TEMP_OFFSET = doc["temp_offset"];
          }
  
  
          if (doc.containsKey("ap_timeout"))
          {
              AP_TIMEOUT = doc["ap_timeout"];
          }
  
          if (doc.containsKey("background_effect"))
          {
              BACKGROUND_EFFECT = getEffectIndex(doc["background_effect"].as<const char *>());
          }
  
          if (doc.containsKey("min_brightness"))
          {
              MIN_BRIGHTNESS = doc["min_brightness"];
          }
  
          if (doc.containsKey("max_brightness"))
          {
              MAX_BRIGHTNESS = doc["max_brightness"];
          }
  
          if (doc.containsKey("ldr_factor"))
          {
              LDR_FACTOR = doc["ldr_factor"].as<float>();
          }
  
          if (doc.containsKey("ldr_gamma"))
          {
              LDR_GAMMA = doc["ldr_gamma"].as<float>();
          }
  
          if (doc.containsKey("hum_offset"))
          {
              HUM_OFFSET = doc["hum_offset"];
          }
  
          if (doc.containsKey("ha_prefix"))
          {
              HA_PREFIX = doc["ha_prefix"].as<String>();
          }
  
          if (doc.containsKey("stats_interval"))
          {
              STATS_INTERVAL = doc["stats_interval"].as<long>();
          }
  
          if (doc.containsKey("update_check"))
          {
              UPDATE_CHECK = doc["update_check"].as<bool>();
          }
  
          if (doc.containsKey("hostname"))
          {
              HOSTNAME = doc["hostname"].as<String>();
          }
  
          if (doc.containsKey("buzzer_volume"))
          {
              BUZ_VOL = doc["buzzer_volume"].as<bool>();
          }
  
          if (doc.containsKey("web_port"))
          {
              WEB_PORT = doc["web_port"];
          }
  
          if (doc.containsKey("temp_dec_places"))
          {
              TEMP_DECIMAL_PLACES = doc["temp_dec_places"].as<int>();
          }
  
          if (doc.containsKey("rotate_screen"))
          {
              ROTATE_SCREEN = doc["rotate_screen"].as<bool>();
          }
  
          if (doc.containsKey("debug_mode"))
          {
              DEBUG_MODE = doc["debug_mode"].as<bool>();
          }
  
          if (doc.containsKey("new_year"))
          {
              NEWYEAR = doc["new_year"].as<bool>();
          }
  
          if (doc.containsKey("swap_buttons"))
          {
              SWAP_BUTTONS = doc["swap_buttons"].as<bool>();
          }
  
          if (doc.containsKey("ldr_on_ground"))
          {
              LDR_ON_GROUND = doc["ldr_on_ground"].as<bool>();
          }
  
          if (doc.containsKey("button_callback"))
          {
              BUTTON_CALLBACK = doc["button_callback"].as<String>();
          }
  
          if (doc.containsKey("color_correction"))
          {
              auto correction = doc["color_correction"];
              if (correction.is<JsonArray>() && correction.size() == 3)
              {
                  uint8_t r = correction[0];
                  uint8_t g = correction[1];
                  uint8_t b = correction[2];
                  COLOR_CORRECTION.setRGB(r, g, b);
              }
          }
  
          if (doc.containsKey("color_temperature"))
          {
              auto temperature = doc["color_temperature"];
              if (temperature.is<JsonArray>() && temperature.size() == 3)
              {
                  uint8_t r = temperature[0];
                  uint8_t g = temperature[1];
                  uint8_t b = temperature[2];
                  COLOR_TEMPERATURE.setRGB(r, g, b);
              }
          }
  
          file.close();
      }
      else
      {
          if (DEBUG_MODE)
              DEBUG_PRINTLN("未找到开发设置");
      }
  }
  
  void formatSettings()
  {
      Settings.begin("awtrix", false);
      Settings.clear();
      Settings.end();
  }
  
  void loadSettings()
  {
      startLittleFS();
      if (DEBUG_MODE)
          DEBUG_PRINTLN(F("加载用户设置"));
      Settings.begin("awtrix", false);
      BRIGHTNESS = Settings.getUInt("BRI", 120);
      AUTO_BRIGHTNESS = Settings.getBool("ABRI", false);
      UPPERCASE_LETTERS = Settings.getBool("UPPER", true);
      TEXTCOLOR_888 = Settings.getUInt("TCOL", 0xFFFFFF);
      CALENDAR_HEADER_COLOR = Settings.getUInt("CHCOL", 0xFF0000);
      CALENDAR_TEXT_COLOR = Settings.getUInt("CTCOL", 0x000000);
      CALENDAR_BODY_COLOR = Settings.getUInt("CBCOL", 0xFFFFFF);
      TRANS_EFFECT = Settings.getUInt("TEFF", 1);
      TIME_MODE = Settings.getUInt("TMODE", 1);
      TIME_COLOR = Settings.getUInt("TIME_COL", 0);
      DATE_COLOR = Settings.getUInt("DATE_COL", 0);
      TEMP_COLOR = Settings.getUInt("TEMP_COL", 0);
      HUM_COLOR = Settings.getUInt("HUM_COL", 0);
      WDC_ACTIVE = Settings.getUInt("WDCA", 0xFFFFFF);
      WDC_INACTIVE = Settings.getUInt("WDCI", 0x666666);
      AUTO_TRANSITION = Settings.getBool("ATRANS", true);
      SHOW_WEEKDAY = Settings.getBool("WD", true);
      TIME_PER_TRANSITION = Settings.getUInt("TSPEED", 400);
      TIME_PER_APP = Settings.getUInt("ATIME", 7000);
      TIME_FORMAT = Settings.getString("TFORMAT", "%H %M");
      DATE_FORMAT = Settings.getString("DFORMAT", "%d.%m.%y");
      START_ON_MONDAY = Settings.getBool("SOM", true);
      BLOCK_NAVIGATION = Settings.getBool("BLOCKN", false);
      IS_CELSIUS = Settings.getBool("CEL", true);
      SHOW_TIME = Settings.getBool("TIM", true);
      SHOW_DATE = Settings.getBool("DAT", false);
      SHOW_TEMP = Settings.getBool("TEMP", true);
      SHOW_HUM = Settings.getBool("HUM", true);
      MATRIX_LAYOUT = Settings.getUInt("MAT", 0);
      SCROLL_SPEED = Settings.getUInt("SSPEED", 100);
      SOUND_ACTIVE = Settings.getBool("SOUND", true);
      SOUND_VOLUME = Settings.getUInt("VOL", 25);
      Settings.end();
      uniqueID = getID();
      MQTT_PREFIX = String(uniqueID);
      HOSTNAME = String(uniqueID);
      loadDevSettings();
  }
  
  void saveSettings()
  {
      if (DEBUG_MODE)
          DEBUG_PRINTLN(F("保存用户设置"));
      Settings.begin("awtrix", false);
      Settings.putUInt("CHCOL", CALENDAR_HEADER_COLOR);
      Settings.putUInt("CTCOL", CALENDAR_TEXT_COLOR);
      Settings.putUInt("CBCOL", CALENDAR_BODY_COLOR);
      Settings.putUInt("TEFF", TRANS_EFFECT);
      Settings.putUInt("BRI", BRIGHTNESS);
      Settings.putBool("WD", SHOW_WEEKDAY);
      Settings.putBool("ABRI", AUTO_BRIGHTNESS);
      Settings.putBool("BLOCKN", BLOCK_NAVIGATION);
      Settings.putBool("ATRANS", AUTO_TRANSITION);
      Settings.putBool("UPPER", UPPERCASE_LETTERS);
      Settings.putUInt("TCOL", TEXTCOLOR_888);
      Settings.putUInt("TMODE", TIME_MODE);
      Settings.putUInt("TIME_COL", TIME_COLOR);
      Settings.putUInt("DATE_COL", DATE_COLOR);
      Settings.putUInt("TEMP_COL", TEMP_COLOR);
      Settings.putUInt("HUM_COL", HUM_COLOR);
      Settings.putUInt("WDCA", WDC_ACTIVE);
      Settings.putUInt("WDCI", WDC_INACTIVE);
      Settings.putUInt("TSPEED", TIME_PER_TRANSITION);
      Settings.putUInt("ATIME", TIME_PER_APP);
      Settings.putString("TFORMAT", TIME_FORMAT);
      Settings.putString("DFORMAT", DATE_FORMAT);
      Settings.putBool("SOM", START_ON_MONDAY);
      Settings.putBool("CEL", IS_CELSIUS);
      Settings.putBool("TIM", SHOW_TIME);
      Settings.putBool("DAT", SHOW_DATE);
      Settings.putBool("TEMP", SHOW_TEMP);
      Settings.putBool("HUM", SHOW_HUM);
      Settings.putUInt("SSPEED", SCROLL_SPEED);
      Settings.putBool("SOUND", SOUND_ACTIVE);
      Settings.putUInt("VOL", SOUND_VOLUME);
      Settings.end();
  }