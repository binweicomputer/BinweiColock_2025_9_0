#include "System/Timer.h"
#include "Commons/Common.h"
#include "Commons/Globals.h"
#include "Drivers/Bm563RTC.h"

time_t now;
struct tm *datetime;
unsigned long lastTimerUpdate = 0;
const unsigned long TIMER_UPDATE_INTERVAL = 50; // 50ms更新一次
bool timeNeedsUpdate = true; // 标记时间是否需要更新

time_t timer_time() {
    // 直接返回缓存的时间，不进行RTC读取
    if (timeNeedsUpdate) {
        unsigned long currentMillis = millis();
        if (currentMillis - lastTimerUpdate >= TIMER_UPDATE_INTERVAL || lastTimerUpdate == 0) {
            if (bmc8563RTC.saveRtcTime()) {
                now = mktime(&bm8563Time);
            } else {
                now = time(nullptr);
            }
            lastTimerUpdate = currentMillis;
            timeNeedsUpdate = false; // 重置标记
        }
    }
    return now + (millis() - lastTimerUpdate) / 1000;
}

struct tm* timer_localtime() {
    time_t t = timer_time();
    static struct tm timeinfo;
    localtime_r(&t, &timeinfo);
    return &timeinfo;
}

void timer_tick() {
    // static unsigned long lastPrint = 0;
    // unsigned long start = micros();
    // timeNeedsUpdate = true; // 标记时间需要更新

    timer_time();

    // unsigned long elapsed = micros() - start;

    // // 每5秒打印一次性能信息（仅在调试模式下）
    // if (DEBUG_MODE && millis() - lastPrint > 5000) {
    //     DEBUG_PRINTF("[性能] timer_tick耗时: %lu 微秒\n", elapsed);
    //     lastPrint = millis();
    // }
}