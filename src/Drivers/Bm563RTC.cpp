#include "Drivers/Bm563RTC.h"
#include "Commons/Common.h"
#include "Commons/Globals.h"
#include "System/DateTime.h"
#include <time.h>

struct tm bm8563Time;
const unsigned long Bm8563RTC_::RTC_UPDATE_INTERVAL = 100; // 100ms读取RTC
const unsigned long Bm8563RTC_::NETWORK_SYNC_INTERVAL = 24 * 60 * 60 * 1000; // 24小时

// 单例实例定义
Bm8563RTC_& Bm8563RTC_::getInstance() {
    static Bm8563RTC_ instance;
    return instance;
}

// 全局引用定义
Bm8563RTC_& bmc8563RTC = Bm8563RTC_::getInstance();

bool validateTm(const tm& time) {
    return (time.tm_year >= 0) && 
           (time.tm_mon >= 0 && time.tm_mon <= 11) &&
           (time.tm_mday >= 1 && time.tm_mday <= 31) &&
           (time.tm_hour >= 0 && time.tm_hour <= 23) &&
           (time.tm_min >= 0 && time.tm_min <= 59) &&
           (time.tm_sec >= 0 && time.tm_sec <= 59);
}

bool Bm8563RTC_::init() {
    if(BM8563Init) return true; 

    // 强制重置I2C总线
    Wire1.end();
    delay(100);
    
    if (!Wire1.begin(BM8563_I2C_SDA, BM8563_I2C_SCL)) {
        DEBUG_PRINTLN("[RTC] I2C总线初始化失败");
        return false;
    }
    
    // 验证设备存在性
    Wire1.beginTransmission(0x51);
    uint8_t error = Wire1.endTransmission();
    if(error != 0) {
        DEBUG_PRINTF("[RTC] 设备未响应，错误码: 0x%02X\n", error);
        return false;
    }

    rtc.begin(); 
    BM8563Init = true; 
    DEBUG_PRINTLN("[BM8563] 初始化成功.");
    DEBUG_PRINTLN("[BM8563] 保存时间到RTC结构体中.");
    saveRtcTime(); // 保存时间到RTC结构体中
    // DEBUG_PRINTLN("[BM8563] 注册时间回调(必须在挂载SD卡前调用!).");
    // SdFile::dateTimeCallback(dateTimeCallback); // 注册时间回调（必须在挂载SD卡前调用！）
    DEBUG_PRINTLN("[BM8563] 同步RTC时间到系统时间.");
    syncToSystem(); // 同步RTC时间到系统时间    
    
    return true;
}

//把bm8563时间保存到I2C_BM8563 rtc结构体中  
bool Bm8563RTC_::saveRtcTime() {
    static unsigned long lastReadTime = 0;
    unsigned long currentTime = millis();

    // 最小间隔限制（避免过于频繁调用）
    if (currentTime - lastReadTime < 10 && lastReadTime != 0) {
        return true;
    }
    lastReadTime = currentTime;

    if(BM8563Init){
        I2C_BM8563_DateTypeDef dateStruct;
        I2C_BM8563_TimeTypeDef timeStruct;

        // 直接读取，不进行过多验证（提高速度）
        rtc.getDate(&dateStruct);
        rtc.getTime(&timeStruct);

        // 基本边界检查
        if (dateStruct.year < 2020 || dateStruct.year > 2030) {
            return false;
        }

        // 转换时间结构体
        bm8563Time.tm_sec = timeStruct.seconds;
        bm8563Time.tm_min = timeStruct.minutes;
        bm8563Time.tm_hour = timeStruct.hours;
        bm8563Time.tm_mday = dateStruct.date;
        bm8563Time.tm_mon = dateStruct.month - 1;
        bm8563Time.tm_year = dateStruct.year - 1900;
        bm8563Time.tm_wday = dateStruct.weekDay;

        // 移除复杂的调试输出
        if (DEBUG_MODE) {
            static unsigned long lastDebug = 0;
            if (millis() - lastDebug > 5000) { // 每5秒输出一次
                DEBUG_PRINTF("[RTC] %02d:%02d:%02d\n", timeStruct.hours, timeStruct.minutes,timeStruct.seconds);
                lastDebug = millis();
            }
        }

        return true;
    }
    return false;
}

// 修改时间同步逻辑
void Bm8563RTC_::syncTimeWithNetwork() {
    DEBUG_PRINTLN("[RTC] 开始网络时间同步");

    // 初始化ezTime并等待同步
    date_time.begin(NTP_TZ.c_str(), use24format, NTP_SERVER, posixTZ);

    // 等待时间同步（最多等待10秒）
    if (!waitForSync(10)) {
        DEBUG_PRINTLN("[RTC] 网络时间同步超时");
        return;
    }

    // 获取网络时间
    time_t now = time(nullptr);
    if (now == 0) {
        DEBUG_PRINTLN("[RTC] 获取网络时间失败");
        return;
    }

    // 使用ezTime获取格式化的时间（自动应用时区）
    String formattedTime = date_time.getFormattedTime();
    DEBUG_PRINTF("[RTC] 网络时间: %s\n", formattedTime.c_str());

    // 从ezTime获取各个时间组件
    int year = date_time.getYear();
    int month = date_time.getMonth();
    int day = date_time.getDay();
    int hour = date_time.getHour();
    int minute = date_time.getMinute();
    int second = date_time.getSecond();

    // 验证时间数据的有效性
    if (year < 2020 || year > 2030 ||
        month < 1 || month > 12 ||
        day < 1 || day > 31 ||
        hour < 0 || hour > 23 ||
        minute < 0 || minute > 59 ||
        second < 0 || second > 59) {
        DEBUG_PRINTLN("[RTC] 网络时间数据无效");
        return;
    }

    // 设置RTC时间
    SetBm8563Time(year, month, day, hour, minute, second);

    // 同步到系统时间
    syncToSystem();

    DEBUG_PRINTLN("[RTC] 网络时间同步完成");
}

/**
 * @brief 打印时间调试信息
 * 
 * 本函数在DEBUG_MODE为假时，打印系统时间、RTC原始时间和转换后的时间，以及对应的UNIX时间戳。
 * 此外，还打印经过时区调整后的系统时间。
 * 
 * @param dateStruct 日期结构体，包含年、月、日信息
 * @param timeStruct 时间结构体，包含时、分、秒信息
 */
void Bm8563RTC_::debugPrintTime(const I2C_BM8563_DateTypeDef& dateStruct,
    const I2C_BM8563_TimeTypeDef& timeStruct) {

    static unsigned long lastDebugPrint = 0;
    unsigned long currentMillis = millis();

    // 极大减少调试输出频率
    if (currentMillis - lastDebugPrint >= 30000 || lastDebugPrint == 0) { // 30秒一次
        if (DEBUG_MODE) {
            DEBUG_PRINTF("[RTC] %04d-%02d-%02d %02d:%02d:%02d\n",
                dateStruct.year, dateStruct.month, dateStruct.date,
                timeStruct.hours, timeStruct.minutes, timeStruct.seconds);
        }
        lastDebugPrint = currentMillis;
    }
}

/*
 * @brief  同步RTC时间到系统时间
*/
void Bm8563RTC_::syncToSystem() {
    // 获取原始RTC时间
    I2C_BM8563_DateTypeDef rtcDate;
    I2C_BM8563_TimeTypeDef rtcTime;
    // 检查RTC是否已初始化
    if(!BM8563Init) {
        Serial.println("读取RTC时间失败");
        return;
    }
    // 从RTC获取日期和时间
    rtc.getDate(&rtcDate);
    rtc.getTime(&rtcTime);

    if (DEBUG_MODE) {
        DEBUG_PRINTF("[原始数据] %04d-%02d-%02d %02d:%02d:%02d",
            rtcDate.year, rtcDate.month, rtcDate.date,
            rtcTime.hours, rtcTime.minutes, rtcTime.seconds);
    }

    // 将RTC时间转换为tm结构体
    tm rtctm = convertToTm(rtcDate, rtcTime);
    time_t utc_time = mktime(&rtctm); // 将tm结构体转换为时间戳
    if (utc_time == -1) {
    DEBUG_PRINTLN("[ERROR] 时间转换失败");
    return;
    }
    // 使用转换后的时间设置系统时间
    time_t local_time = utc_time;
    struct timeval tv = {local_time, 0};
    // 设置系统时间
    if (settimeofday(&tv, nullptr) != 0) {
    DEBUG_PRINTLN("[ERROR] 设置系统时间失败");
    return;
    }

    // 验证结果
    time_t now;
    time(&now);
    if (DEBUG_MODE) {
        DEBUG_PRINTF("[系统时间] %s", ctime(&now));
    }

    I2C_BM8563_DateTypeDef date;
    I2C_BM8563_TimeTypeDef time;
    rtc.getDate(&date);
    rtc.getTime(&time);
    DEBUG_PRINTF("写入后RTC时间: %04d-%02d-%02d %02d:%02d:%02d\n",
        date.year, date.month, date.date, time.hours, time.minutes, time.seconds);
}

/**
 * 手动设置BM8563实时时钟的日期
 * 
 * @param year 年份，例如2023
 * @param month 月份，1到12之间的数字
 * @param day 日期，该月份的天数
 * 
 * 此函数通过接收年、月、日参数来设置实时时钟的日期。它首先将这些值存储在一个结构体中，
 * 然后计算星期几（这是一个可选步骤，取决于具体实现）。最后，它将这些日期信息发送到BM8563实时时钟芯片，
 * 并通过串口打印确认信息。
 */
void Bm8563RTC_::SetBm8563Date(int year, int month, int day){
    // 手动设置日期
    I2C_BM8563_DateTypeDef dateStruct;
    dateStruct.year = year;
    dateStruct.month = month;
    dateStruct.date = day;

    // 计算星期几 (可选)
    dateStruct.weekDay = calculateWeekday(year, month, day);

    // 设置到 BM8563
    rtc.setDate(&dateStruct);

    // 打印确认已设置日期
    Serial.printf("手动年月日设置: %d-%02d-%02d\n", year, month, day);
}

/**
 * 计算给定日期是星期几
 * 
 * 该函数使用蔡勒公式来计算日期对应的星期几蔡勒公式是一种算法，用于计算公历年的任意日期是星期几
 * 
 * @param year 年份，例如2023
 * @param month 月份，1到12之间的数字
 * @param day 日期，月份中的第几天
 * @return 返回星期几，范围为1-7，分别对应星期一到星期日
 * 
 * 注意：如果月份小于3，则将月份视为上一年的13月或14月，并相应调整年份
 */
int Bm8563RTC_::calculateWeekday(int year, int month, int day){
    if (month < 3){    
        month += 12;
        year -= 1;
    }
    int K = year % 100;
    int J = year / 100;
    int weekday = (day + 13 * (month + 1) / 5 + K + K / 4 + J / 4 + 5 * J) % 7;
    return (weekday + 5) % 7 + 1; // 返回值范围为 1-7，对应星期一到星期日
}

/**
 * 设置BM8563实时钟的时间
 * 
 * @param hour    小时值，范围0-23
 * @param minute  分钟值，范围0-59
 * @param second  秒值，范围0-59
 * 
 * 此函数通过接收小时、分钟和秒参数来设置BM8563实时钟的时间。它首先将这些值存储在一个结构体中，
 * 然后通过调用rtc setTime函数将时间设置到BM8563芯片，并通过串口打印出设置的时间以进行确认。
 */
void Bm8563RTC_::SetBm8563Time(int hour, int minute, int second){
    // 手动设置时间
    I2C_BM8563_TimeTypeDef timeStruct;
    timeStruct.hours = hour;
    timeStruct.minutes = minute;
    timeStruct.seconds = second;

    // 设置到 BM8563
    rtc.setTime(&timeStruct);

    // 打印确认已设置时间
    Serial.printf("手动时分秒设置: %02d:%02d:%02d\n", hour, minute, second);
}
 
/**
 * 设置BM8563实时时钟的日期和时间
 * 
 * @param year 年份，例如2023
 * @param month 月份，1至12
 * @param day 日期，1至31
 * @param hour 小时，0至23
 * @param minute 分钟，0至59
 * @param second 秒钟，0至59
 * 
 * 此函数首先调用SetBm8563Time和SetBm8563Date函数分别设置时间（小时、分钟、秒）和日期（年、月、日）
 * 然后通过串口打印出设置的时间和日期信息，格式为"年-月-日 时:分:秒"
 */
void Bm8563RTC_::SetBm8563Time(int year, int month, int day, int hour, int minute, int second){
    // 手动设置时间
    SetBm8563Time(hour, minute, second);
    SetBm8563Date(year, month, day);
    Serial.printf("手动时间设置: %d-%02d-%02d  %02d:%02d:%02d\n", year, month, day, hour, minute, second);

}

/*
* @brief  手动设置RTC时间
*/
void Bm8563RTC_::setTime() {
    String input;
    unsigned long startTime = millis();
    const unsigned long timeout = 30000; // 30秒超时

    Serial.printf("\n ==========================修改BM8563时间==========================\n ");       
    Serial.printf("现在时间: %d-%02d-%02d %02d:%02d:%02d \n",
                    bm8563Time.tm_year + 1900,     
                    bm8563Time.tm_mon + 1,
                    bm8563Time.tm_mday,
                    bm8563Time.tm_hour,
                    bm8563Time.tm_min,
                    bm8563Time.tm_sec);
    Serial.printf("请输入时间 (格式: YYYY/MM/DD HH:MM:SS), 按Q退出, 按R返回:\n");

    while (millis() - startTime < timeout) {       
        if (Serial.available() > 0) {
            input = Serial.readStringUntil('\n');  
            input.trim();

            if (input.equalsIgnoreCase("Q")) {     
                Serial.println("退出时间设置.");   
                return;
            } else if
(input.equalsIgnoreCase("R")) {
                Serial.println("返回上一级.");     
                return;
            }

        // 解析输入的日期和时间
        int year, month, day, hour, minute, second;
        sscanf(input.c_str(), "%d/%d/%d %d:%d:%d", &year, &month, &day, &hour, &minute, &second);

        // 检查输入的时间有效性
        if (year >= 2000 && year <= 2100 && month >= 1 && month <= 12 && 
            day >= 1 && day <= 31 && hour >= 0 && hour < 24 && 
            minute >= 0 && minute < 60 && second >= 0 && second < 60) {
            
            // 显示输入的信息
            Serial.printf("\n==========================修改BM8563时间==========================\n");
            Serial.printf("输入时间: %d-%02d-%02d %02d:%02d:%02d\n",year,month,day,hour,minute,second);
            Serial.printf("请按Y确认修改时间,按R返回上一级。\n");

            // 等待确认
            while (true) {
                while (Serial.available() == 0) {
                    // 等待输入
                }

                String confirm = Serial.readStringUntil('\n');
                confirm.trim(); // 去除空格

                if (confirm.equalsIgnoreCase("Y")) {
                    // 调用设置时间的方法
                    SetBm8563Time(year, month, day, hour, minute, second);
                    Serial.println("BM8563 时间已设置.");
                    return; // 确认设置，退出
                } else if (confirm.equalsIgnoreCase("R")) {
                    Serial.println("返回上一级.");
                    return; // 返回上一级
                } else {
                    Serial.println("无效输入,请按Y确认或按R返回上一级。");
                }
            }
        } else {
            Serial.println("输入的时间无效，请重新输入。");
        }
        } else {
            // 如果没有输入，检查是否超时
            if (millis() - startTime >= timeout) {
                Serial.println("超时，自动退出时间设置.");
                return;
            }
        }
        delay(100); // 避免过度占用CPU
    }

    Serial.println("超时，自动退出时间设置.");     
}

/*
 * @brief  手动设置RTC日期
*/
void Bm8563RTC_::setDate() {
    String input;

    Serial.printf("\n==========================修改BM8563日期==========================\n");
    Serial.printf("现在日期: %d-%02d-%02d \n ",
                            bm8563Time.tm_year,
                            bm8563Time.tm_mon,
                            bm8563Time.tm_mday);
    Serial.printf("请输入日期 (格式: YYYY/MM/DD), 按Q退出, 按R返回:\n");

    while (true) {
        while (Serial.available() == 0) {
            // 等待输入
        }

        input = Serial.readStringUntil('\n');
        input.trim(); // 去除空格

        if (input.equalsIgnoreCase("Q")) {
            Serial.println("退出日期设置.");
            return; // 退出设置
        } else if (input.equalsIgnoreCase("R")) {
            Serial.println("返回上一级.");
            return; // 返回上一级
        }

        // 解析输入的日期
        int year, month, day;
        sscanf(input.c_str(), "%d/%d/%d", &year, &month, &day);

        // 检查输入的日期有效性
        if (year >= 2000 && year <= 2100 && month >= 1 && month <= 12 && day >= 1 && day <= 31) {
            
            // 显示输入的信息
            Serial.printf("\n==========================修改BM8563日期==========================\n");
            Serial.printf("输入日期: %d-%02d-%02d\n", 
                          year,
                          month,
                          day);
            Serial.printf("请按Y确认修改日期,按R返回上一级。\n");

            // 等待确认
            while (true) {
                while (Serial.available() == 0) {
                    // 等待输入
                }

                String confirm = Serial.readStringUntil('\n');
                confirm.trim(); // 去除空格

                if (confirm.equalsIgnoreCase("Y")) {
                    // 调用设置日期的方法
                    SetBm8563Date(year, month, day);
                    Serial.println("BM8563 日期已设置.");
                    return; // 确认设置，退出
                } else if (confirm.equalsIgnoreCase("R")) {
                    Serial.println("返回上一级.");
                    return; // 返回上一级
                } else {
                    Serial.println("无效输入,请按Y确认或按R返回上一级。");
                }
            }
        } else {
            Serial.println("输入的日期无效，请重新输入。");
        }
    }
}

void Bm8563RTC_::autoSyncTimeIfNeeded() {
    // 检查是否需要同步时间（每24小时同步一次）
    static unsigned long lastSyncTime = 0;
    unsigned long currentTime = millis();

    // 如果距离上次同步超过24小时（86400000毫秒）或者初次启动
    if (currentTime - lastSyncTime > NETWORK_SYNC_INTERVAL || lastSyncTime == 0) {
        // 检查WiFi是否连接
        if (WiFi.status() == WL_CONNECTED) {
            DEBUG_PRINTLN("[RTC] 24小时自动同步网络时间");
            syncTimeWithNetwork();
            lastSyncTime = currentTime;
        } else {
            DEBUG_PRINTLN("[RTC] WiFi未连接，跳过时间同步");
        }
    }
}