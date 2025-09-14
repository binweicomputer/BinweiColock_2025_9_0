#include "System/DateTime.h"
#include "Commons/Globals.h"


DateTime_& date_time = DateTime_::getInstance();

// 单例模式
DateTime_& DateTime_::getInstance() {
    static DateTime_ instance;
    return instance;
}


void DateTime_::begin(const char *timeZone, bool use24format, const char *ntpServer = NTP_SERVER, const char *posixTZ = ""){
  Serial.printf("[Time] NTP Server: %s, Timezone: %s\n", ntpServer, timeZone);
  ezt::setServer(String(ntpServer));

  // 设置重试次数和超时
  ezt::setInterval(300*12); // 5分钟同步一次

  if (strlen(posixTZ) > 1) { 
    myTZ.setPosix(posixTZ);
  } else {
    myTZ.setLocation(timeZone);    // 使用自动 eztime 远程查找
  }

  this->use24hFormat = use24format;
  ezt::updateNTP();

  if (!waitForSync(15)) {  // 等待同步，但设置合理的超时
    DEBUG_PRINTLN("[Time] 时间同步超时");
  }
}

String DateTime_::getFormattedTime(){
  return myTZ.dateTime();
}

String DateTime_::getFormattedTime(const char *format){
  return myTZ.dateTime(format);
}

char *DateTime_::getHour(const char *format){
  static char buffer[3] = {'\0'};
  strncpy(buffer, myTZ.dateTime((use24hFormat ? "H" : "h")).c_str(), sizeof(buffer));
  return buffer;
}

char *DateTime_::getMinute(const char *format){
  static char buffer[3] = {'\0'};
  strncpy(buffer, myTZ.dateTime("i").c_str(), sizeof(buffer));
  return buffer;
}

int DateTime_::getHour(){
  return myTZ.dateTime((use24hFormat ? "H" : "h")).toInt();
}

int DateTime_::getMinute(){
  return myTZ.dateTime("i").toInt();
}

int DateTime_::getSecond(){
  return myTZ.dateTime("s").toInt();
}

int DateTime_::getDay() {
  return myTZ.dateTime("d").toInt();
}
int DateTime_::getMonth(){
  return myTZ.dateTime("m").toInt();
}

int DateTime_::getYear(){
  return myTZ.dateTime("Y").toInt();
}

int DateTime_::getWeekday() {
  return myTZ.dateTime("w").toInt()-1;
}

long DateTime_::getMilliseconds() {
  return myTZ.ms(TIME_NOW);
}

bool DateTime_::isAM() {
  return myTZ.isAM();
}

bool DateTime_::is24hFormat() {
  return this->use24hFormat;
}