#include <Arduino.h>
#include "Drivers/DisplayManager.h"
#include "Drivers/PeripheryManager.h"
#include "Drivers/MQTTManager.h"
#include "Server/ServerManager.h"
#include "Commons/Globals.h"
#include "Commons/Common.h"
#include "Server/UpdateManager.h"
#include "System/timer.h"
#include <esp_task_wdt.h>
#include "Drivers/Bm563RTC.h"
#include "WiFi.h"

TaskHandle_t taskHandle;
volatile bool StopTask = false;
bool stopBoot;

void BootAnimation(void *parameter)
{
  const TickType_t xDelay = 1 / portTICK_PERIOD_MS;
  while (true)
  {
    if (StopTask)
    {
      break;
    }
    DisplayManager.HSVtext(4, 6, "AWTRIX", true, 0);
    vTaskDelay(xDelay);
  }
  vTaskDelete(NULL);
}

void setup(){
  pinMode(15, OUTPUT);
  digitalWrite(15, LOW);
  delay(2000);
  Serial.begin(115200);
  startLittleFS(); // 初始化LittleFS文件系统
  loadSettings();
   
  PeripheryManager.setup();
  ServerManager.loadSettings();
  DisplayManager.setup();
  DisplayManager.HSVtext(9, 6, VERSION, true, 0);
  
  esp_task_wdt_init(30, true); // 30秒超时 初始化看门狗
  esp_task_wdt_add(NULL); //

  delay(500);
  xTaskCreatePinnedToCore(BootAnimation, "Task", 10000, NULL, 1, &taskHandle, 0);
  ServerManager.setup();
  if (ServerManager.isConnected)  {
    if (WiFi.status() == WL_CONNECTED) {
      DEBUG_PRINTLN("[系统] 启动时同步网络时间");
      bmc8563RTC.syncTimeWithNetwork();
    }
    DisplayManager.loadNativeApps();
    DisplayManager.loadCustomApps();
    UpdateManager.setup();
    DisplayManager.startArtnet();
    StopTask = true;
    float x = 4;
    String textForDisplay = "AWTRIX   " + ServerManager.myIP.toString();

    if (WEB_PORT != 80) {
      textForDisplay += ":" + String(WEB_PORT);
    }

    int textLength = textForDisplay.length() * 4;
    while (x >= -textLength){
      DisplayManager.HSVtext(x, 6, textForDisplay.c_str(), true, 0);
      x -= 0.18;
    }

    
      if (MQTT_HOST != "") {
        DisplayManager.HSVtext(4, 6, "MQTT...", true, 0);
        MQTTManager.setup();
        MQTTManager.tick();
      }
    
  }
  else {
    AP_MODE = true;
    StopTask = true;
  }
  delay(200);
  DisplayManager.setBrightness(BRIGHTNESS);
}

void loop(){
  esp_task_wdt_reset();// 重置看门狗

  timer_tick();
  ServerManager.tick();
  DisplayManager.tick();
  PeripheryManager.tick();

  if (ServerManager.isConnected){ 
    bmc8563RTC.autoSyncTimeIfNeeded();
    MQTTManager.tick();
  }
  delay(5);
}
