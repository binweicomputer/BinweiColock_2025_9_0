#pragma once
#include <Arduino.h>
#include "I2C_BM8563.h"     
#include "Commons/Common.h"

class Bm8563RTC_ {
    private:
        Bm8563RTC_() = default;                      // 私有构造函数，禁止外部实例化
        TwoWire* _i2cPort;
        I2C_BM8563 rtc;
        unsigned long lastRtcUpdate;  // 添加时间缓存时间戳
        static const unsigned long NETWORK_SYNC_INTERVAL; // 添加网络同步间隔
        
        Bm8563RTC_(const Bm8563RTC_&) = delete;     // 删除拷贝构造函数和赋值操作符
        void operator=(const Bm8563RTC_&) = delete;  
    
    public:
        static Bm8563RTC_ & getInstance();              // 返回单例实例
        static const unsigned long RTC_UPDATE_INTERVAL; // 添加更新间隔常量
    
        bool init(); 
        bool saveRtcTime();
        void syncTimeWithNetwork();             // 使用网络时间同步RTC  
        void debugPrintTime(const I2C_BM8563_DateTypeDef& dateStruct, const I2C_BM8563_TimeTypeDef& timeStruct);
        void syncToSystem();                    // 将RTC时间同步到系统时钟
        void autoSyncTimeIfNeeded(); // 自动同步时间，如果需要的话
    
        void SetBm8563Date(int year, int month, int day);
        int calculateWeekday(int year, int month, int day);
        void SetBm8563Time(int hour, int minute, int second);
        void SetBm8563Time(int year, int month, int day, int hour, int minute, int second);
        void setTime();// 通过串口设置RTC时间
        void setDate();/// 通过串口设置RTC日期

    
    private:
        /**
         * 将RTC（实时时钟）的原始数据转换为标准的tm结构体
         * 此函数主要用于将从BM8563 RTC芯片读取的日期和时间数据转换为C标准库中的tm结构体格式
         * 这样做是为了方便后续处理和使用这些时间数据，因为tm结构体是C标准库中广泛使用的日期时间表示方法
         * 
         * @param date RTC芯片返回的日期数据，包含年、月、日信息
         * @param time RTC芯片返回的时间数据，包含时、分、秒信息
         * 
         * @return 转换后的tm结构体如果输入的日期或时间数据无效，则返回一个空的tm结构体
         */
        tm convertToTm(const I2C_BM8563_DateTypeDef &date,      // RTC原始数据转标准tm结构
            const I2C_BM8563_TimeTypeDef &time) {
            tm tmStruct;
            memset(&tmStruct, 0, sizeof(tm));
    
            if(date.year < 2020 || date.year > 2100 ||
            date.month < 1 || date.month > 12 ||
            date.date < 1 || date.date > 31 ||
            time.hours > 23 || time.minutes > 59 || time.seconds > 59) {
            return tmStruct;                                    // 返回空结构体表示错误
            }
    
            tmStruct.tm_year = date.year - 1900;
            tmStruct.tm_mon  = date.month - 1;
            tmStruct.tm_mday = date.date;
            tmStruct.tm_hour = time.hours;
            tmStruct.tm_min  = time.minutes;
            tmStruct.tm_sec  = time.seconds;
            tmStruct.tm_isdst = -1;
    
            mktime(&tmStruct);                              // 自动修正非法日期（如2月30日→3月2日）
    
            return tmStruct;
        }
    
    };
        
    extern Bm8563RTC_ &bmc8563RTC; 