#include "I2C_BM8563.h"
/**
 * I2C_BM8563类的构造函数
 * 该构造函数用于初始化I2C通信的设备地址和端口
 * 
 * @param deviceAddress 设备的I2C地址，用于在I2C总线上标识设备
 * @param i2cPort 一个TwoWire对象的引用，用于进行I2C通信
 */
I2C_BM8563::I2C_BM8563(uint8_t deviceAddress, TwoWire &i2cPort) {
  _deviceAddress = deviceAddress;
  _i2cPort = &i2cPort;
}

/**
 * I2C_BM8563类的初始化函数
 * 该函数用于初始化BM8563实时时钟芯片，通过I2C接口进行通信
 * 它通过向设备寄存器写入初始配置来设置芯片的工作模式
 */
void I2C_BM8563::begin(void) {
  _i2cPort->beginTransmission(_deviceAddress);
  _i2cPort->write(0x00);
  _i2cPort->write(0x00);
  _i2cPort->write(0x00);
  _i2cPort->endTransmission();
}

/**
 * @brief 检查电压是否过低
 *
 * 本函数通过读取寄存器中的数据来判断电压是否过低。具体来说，它关心的是数据的最高位，
 * 因为这位被用来表示电压状态。如果这位被置位，表示电压过低。
 *
 * @return bool 返回一个布尔值，如果电压过低则为true，否则为false。
 */
bool I2C_BM8563::getVoltLow() {
  uint8_t data = ReadReg(0x02);
  return data & 0x80; // RTCC_VLSEC_MASK
}

/**
 * 将BCD码转换为字节
 * BCD码(Binary-Coded Decimal)是一种用二进制编码十进制数字的方式
 * 这个函数的目的是将以BCD码形式存储的小时和分钟转换为字节形式
 * 
 * @param value 一个包含BCD码的字节，代表小时或分钟
 * @return 转换后的字节值
 */
uint8_t I2C_BM8563::bcd2ToByte(uint8_t value) {
  uint8_t tmp = 0;
  tmp = ((uint8_t)(value & (uint8_t)0xF0) >> (uint8_t)0x4) * 10;
  return (tmp + (value & (uint8_t)0x0F));
}

/**
 * 将一个字节转换为两位BCD码
 * BCD码（Binary-Coded Decimal）是一种用二进制编码十进制数字的方式
 * 这个函数的目的是将一个二进制值转换为BCD格式，以便于在需要显示或处理十进制数字时使用
 * 
 * @param value 待转换的二进制值，应小于等于99
 * @return 转换后的BCD码
 */
uint8_t I2C_BM8563::byteToBcd2(uint8_t value) {
  uint8_t bcdhigh = 0;

  while (value >= 10) {
    bcdhigh++;
    value -= 10;
  }

  return ((uint8_t)(bcdhigh << 4) | value);
}

/**
 * I2C_BM8563类中的getTime方法
 * 用于从BM8563实时时钟芯片读取当前时间
 * 
 * @param I2C_BM8563_TimeStruct 指向一个I2C_BM8563_TimeTypeDef结构体的指针，用于存储读取到的时间信息
 */
void I2C_BM8563::getTime(I2C_BM8563_TimeTypeDef* I2C_BM8563_TimeStruct) {
  uint8_t buf[3] = {0};

  _i2cPort->beginTransmission(_deviceAddress);
  _i2cPort->write(0x02);
  _i2cPort->endTransmission(false);
  _i2cPort->requestFrom(_deviceAddress, 3);

  while (_i2cPort->available()) {
    buf[0] = _i2cPort->read();
    buf[1] = _i2cPort->read();
    buf[2] = _i2cPort->read();
  }

  I2C_BM8563_TimeStruct->seconds = bcd2ToByte(buf[0] & 0x7f);
  I2C_BM8563_TimeStruct->minutes = bcd2ToByte(buf[1] & 0x7f);
  I2C_BM8563_TimeStruct->hours   = bcd2ToByte(buf[2] & 0x3f);
}

/**
 * 设置BM8563实时时钟的时间
 * 
 * 此函数通过I2C协议向BM8563芯片发送时间数据，包括小时、分钟和秒
 * 它使用了BCD（二进制编码十进制）格式来表示时间数据，因为BM8563芯片要求以BCD格式接收时间信息
 * 
 * @param I2C_BM8563_TimeStruct 指向一个I2C_BM8563_TimeTypeDef结构体的指针，该结构体包含了要设置的时间信息
 * 如果传入的指针为NULL，则函数直接返回，不进行任何操作
 */
void I2C_BM8563::setTime(I2C_BM8563_TimeTypeDef* I2C_BM8563_TimeStruct) {
  if (I2C_BM8563_TimeStruct == NULL) {
    return;
  }

  _i2cPort->beginTransmission(_deviceAddress);
  _i2cPort->write(0x02);
  _i2cPort->write(byteToBcd2(I2C_BM8563_TimeStruct->seconds));
  _i2cPort->write(byteToBcd2(I2C_BM8563_TimeStruct->minutes));
  _i2cPort->write(byteToBcd2(I2C_BM8563_TimeStruct->hours));
  _i2cPort->endTransmission();
}

/**
 * @brief 从BM8563实时钟芯片读取日期信息
 * 
 * 本函数通过I2C协议与BM8563芯片通信，获取并解析日期数据，包括日、星期、月和年。
 * 日期数据以BCD格式存储在芯片中，因此需要转换为二进制格式。
 * 
 * @param I2C_BM8563_DateStruct 指向一个结构体的指针，用于存储读取到的日期信息
 */
void I2C_BM8563::getDate(I2C_BM8563_DateTypeDef* I2C_BM8563_DateStruct) {
  uint8_t buf[4] = {0};

  _i2cPort->beginTransmission(_deviceAddress);
  _i2cPort->write(0x05);
  _i2cPort->endTransmission(false);
  _i2cPort->requestFrom(_deviceAddress, 4);

  while (_i2cPort->available()) {
    buf[0] = _i2cPort->read();
    buf[1] = _i2cPort->read();
    buf[2] = _i2cPort->read();
    buf[3] = _i2cPort->read();
  }

  I2C_BM8563_DateStruct->date    = bcd2ToByte(buf[0] & 0x3f);
  I2C_BM8563_DateStruct->weekDay = bcd2ToByte(buf[1] & 0x07);
  I2C_BM8563_DateStruct->month   = bcd2ToByte(buf[2] & 0x1f);

  if (buf[2] & 0x80) {
    I2C_BM8563_DateStruct->year = 1900 + bcd2ToByte(buf[3] & 0xff);
  } else {
    I2C_BM8563_DateStruct->year = 2000 + bcd2ToByte(buf[3] & 0xff);
  }
}

/**
 * @brief 设置BM8563实时时钟的日历日期
 * 
 * 该函数通过I2C协议向BM8563实时时钟芯片发送日期数据，包括日、星期、月和年。
 * 它首先检查传入的日期结构体指针是否为NULL，如果为NULL则直接返回。
 * 然后，它启动I2C传输，向设备发送日期数据，包括将日期和月份转换为BCD格式。
 * 对于年份，它会检查是否小于2000年，如果是，则设置月份寄存器的最高位以表示19xx年。
 * 最后，它结束I2C传输。
 * 
 * @param I2C_BM8563_DateStruct 指向日期结构体的指针，该结构体包含日期信息
 */
void I2C_BM8563::setDate(I2C_BM8563_DateTypeDef* I2C_BM8563_DateStruct) {
  if (I2C_BM8563_DateStruct == NULL) {
    return;
  }

  _i2cPort->beginTransmission(_deviceAddress);
  _i2cPort->write(0x05);
  _i2cPort->write(byteToBcd2(I2C_BM8563_DateStruct->date));
  _i2cPort->write(byteToBcd2(I2C_BM8563_DateStruct->weekDay));

  if (I2C_BM8563_DateStruct->year < 2000) {
    _i2cPort->write(byteToBcd2(I2C_BM8563_DateStruct->month) | 0x80);
    _i2cPort->write(byteToBcd2((uint8_t)(I2C_BM8563_DateStruct->year % 100)));
  } else {
    _i2cPort->write(byteToBcd2(I2C_BM8563_DateStruct->month) | 0x00);
    _i2cPort->write(byteToBcd2((uint8_t)(I2C_BM8563_DateStruct->year % 100)));
  }

  _i2cPort->endTransmission();
}

/**
 * 在I2C_BM8563类中定义了WriteReg成员函数，用于向BM8563实时时钟芯片的指定寄存器写入数据。
 * 
 * @param reg 要写入数据的寄存器地址。
 * @param data 要写入寄存器的数据。
 * 
 * 此函数首先启动I2C总线上的数据传输，然后发送寄存器地址和数据到BM8563芯片，
 * 最后结束数据传输。这是与BM8563芯片通信的低级函数之一，用于实现对芯片的配置和操作。
 */
void I2C_BM8563::WriteReg(uint8_t reg, uint8_t data) {
  _i2cPort->beginTransmission(_deviceAddress);
  _i2cPort->write(reg);
  _i2cPort->write(data);
  _i2cPort->endTransmission();
}

/**
 * 从BM8563设备的指定寄存器中读取一个字节的数据
 * 
 * @param reg 指定要读取数据的寄存器地址
 * @return 返回从指定寄存器中读取到的数据
 */
uint8_t I2C_BM8563::ReadReg(uint8_t reg) {
  _i2cPort->beginTransmission(_deviceAddress);
  _i2cPort->write(reg);
  _i2cPort->endTransmission(false);
  _i2cPort->requestFrom(_deviceAddress, 1);
  return _i2cPort->read();
}

/**
 * 设置BM8563实时时钟的闹钟中断
 * 
 * 此函数配置BM8563芯片的闹钟中断，允许用户在指定时间后触发中断
 * 它通过修改设备的寄存器来设置闹钟的时间和中断类型
 * 
 * @param afterSeconds 闹钟触发前的秒数如果为负，则禁用闹钟中断
 * @return 成功设置的闹钟时间（秒），如果禁用了闹钟则返回-1
 */
int I2C_BM8563::SetAlarmIRQ(int afterSeconds) {
  uint8_t reg_value = 0;
  reg_value = ReadReg(0x01);

  if (afterSeconds < 0) {
    reg_value &= ~(1 << 0);
    WriteReg(0x01, reg_value);
    reg_value = 0x03;
    WriteReg(0x0E, reg_value);
    return -1;
  }

  uint8_t type_value = 2;
  uint8_t div = 1;
  if (afterSeconds > 255) {
    div = 60;
    type_value = 0x83;
  } else {
    type_value = 0x82;
  }

  afterSeconds = (afterSeconds / div) & 0xFF;
  WriteReg(0x0F, afterSeconds);
  WriteReg(0x0E, type_value);

  reg_value |= (1 << 0);
  reg_value &= ~(1 << 7);
  WriteReg(0x01, reg_value);
  return afterSeconds * div;
}

/**
 * @brief 设置BM8563的闹钟中断
 * 
 * 该函数根据提供的时间结构体配置BM8563的闹钟中断。如果设置了分钟或小时字段，
 * 则启用闹钟中断；否则，禁用闹钟中断。该函数还负责将时间值转换为BCD格式，
 * 并更新相应的寄存器以配置闹钟。
 * 
 * @param I2C_BM8563_TimeStruct 包含闹钟时间设置的时间结构体
 * @return int 返回中断设置的结果，1表示成功设置中断，0表示未设置中断
 */
int I2C_BM8563::SetAlarmIRQ(const I2C_BM8563_TimeTypeDef &I2C_BM8563_TimeStruct) {
  uint8_t irq_enable = false;
  uint8_t out_buf[4] = {0x80, 0x80, 0x80, 0x80};

  if (I2C_BM8563_TimeStruct.minutes >= 0) {
    irq_enable = true;
    out_buf[0] = byteToBcd2(I2C_BM8563_TimeStruct.minutes) & 0x7f;
  }

  if (I2C_BM8563_TimeStruct.hours >= 0) {
    irq_enable = true;
    out_buf[1] = byteToBcd2(I2C_BM8563_TimeStruct.hours) & 0x3f;
  }

  out_buf[2] = 0x80;
  out_buf[3] = 0x80;

  uint8_t reg_value = ReadReg(0x01);

  if (irq_enable) {
    reg_value |= (1 << 1);
  } else {
    reg_value &= ~(1 << 1);
  }

  for (int i = 0; i < 4; i++) {
    WriteReg(0x09 + i, out_buf[i]);
  }
  WriteReg(0x01, reg_value);

  return irq_enable ? 1 : 0;
}

/**
 * @brief 设置BM8563的闹钟中断
 * 
 * 该函数根据提供的日期和时间参数配置BM8563的闹钟中断。如果提供了有效的分钟、小时、日期或星期几，
 * 则相应的闹钟中断使能位会被设置。如果所有这些值都未设置（即都为-1），则闹钟中断被禁用。
 * 
 * @param I2C_BM8563_DateStruct 包含日期信息的结构体，用于设置闹钟的日期部分
 * @param I2C_BM8563_TimeStruct 包含时间信息的结构体，用于设置闹钟的时间部分
 * @return int 返回中断使能状态，1表示已使能中断，0表示未使能中断
 */
int I2C_BM8563::SetAlarmIRQ(const I2C_BM8563_DateTypeDef &I2C_BM8563_DateStruct, const I2C_BM8563_TimeTypeDef &I2C_BM8563_TimeStruct) {
  uint8_t irq_enable = false;
  uint8_t out_buf[4] = {0x80, 0x80, 0x80, 0x80};

  if (I2C_BM8563_TimeStruct.minutes >= 0) {
    irq_enable = true;
    out_buf[0] = byteToBcd2(I2C_BM8563_TimeStruct.minutes) & 0x7f;
  }

  if (I2C_BM8563_TimeStruct.hours >= 0) {
    irq_enable = true;
    out_buf[1] = byteToBcd2(I2C_BM8563_TimeStruct.hours) & 0x3f;
  }

  if (I2C_BM8563_DateStruct.date >= 0) {
    irq_enable = true;
    out_buf[2] = byteToBcd2(I2C_BM8563_DateStruct.date) & 0x3f;
  }

  if (I2C_BM8563_DateStruct.weekDay >= 0) {
    irq_enable = true;
    out_buf[3] = byteToBcd2(I2C_BM8563_DateStruct.weekDay) & 0x07;
  }

  uint8_t reg_value = ReadReg(0x01);

  if (irq_enable) {
    reg_value |= (1 << 1);
  } else {
    reg_value &= ~(1 << 1);
  }

  for (int i = 0; i < 4; i++) {
    WriteReg(0x09 + i, out_buf[i]);
  }
  WriteReg(0x01, reg_value);

  return irq_enable ? 1 : 0;
}

// 清除BM8563实时时钟的日历中断和闹钟中断
void I2C_BM8563::clearIRQ() {
  uint8_t data = ReadReg(0x01);
  WriteReg(0x01, data & 0xf3);
}

/**
 * 禁用BM8563实时时钟的日历中断功能
 * 此函数首先清除任何现有的中断请求（IRQ），然后通过修改控制寄存器来禁用中断功能
 */
void I2C_BM8563::disableIRQ() {
  clearIRQ();
  uint8_t data = ReadReg(0x01);
  WriteReg(0x01, data & 0xfC);
}
