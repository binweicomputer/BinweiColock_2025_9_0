#include "System/effects.h"
#include "Commons/Common.h"

const CRGBPalette16 palette = RainbowColors_p;
CRGB tempLeds[32][8];

void Pacifica(FastLED_NeoMatrix *matrix, int16_t x, int16_t y, EffectSettings *settings)
{
    static uint32_t sPacificaTime = 0;
    sPacificaTime += settings->speed;
    uint16_t matrixWidth = matrix->width();
    uint16_t matrixHeight = matrix->height();
    for (uint16_t i = 0; i < matrixWidth; i++)
    {
        for (uint16_t j = 0; j < matrixHeight; j++)
        {
            uint16_t ulx, uly;
            ulx = (sPacificaTime / 8) - (i * 16);
            uly = (sPacificaTime / 4) + (j * 16);
            uint16_t v = 0;
            v += sin16(ulx * 6 + sPacificaTime / 2) / 8 + 127;
            v += sin16(uly * 9 + sPacificaTime / 2) / 8 + 127;
            v += sin16(ulx * 7 + uly * 2 - sPacificaTime) / 16;
            v = v / 3;
            CRGB color = ColorFromPalette(settings->palette, v, 255, settings->blend ? LINEARBLEND : NOBLEND);
            matrix->drawPixel(x + i, y + j, color);
        }
    }
}

void TheaterChase(FastLED_NeoMatrix *matrix, int16_t x, int16_t y, EffectSettings *settings)
{
    static uint16_t j = 0;
    static uint32_t lastUpdate = 0;
    if (millis() - lastUpdate > 100 - settings->speed * 10)
    {
        lastUpdate = millis();
        j += 1;
    }

    uint16_t matrixWidth = matrix->width();
    uint16_t matrixHeight = matrix->height();
    for (uint16_t i = 0; i < matrixWidth; i++)
    {
        for (uint16_t k = 0; k < matrixHeight; k++)
        {
            if ((i + j) % 3 == 0)
            {
                uint8_t colorIndex = (i * 256 / matrixWidth) & 255;
                CRGB color = ColorFromPalette(settings->palette, colorIndex, 255, settings->blend ? LINEARBLEND : NOBLEND);
                matrix->drawPixel(x + i, y + k, color);
            }
            else
            {
                matrix->drawPixel(x + i, y + k, matrix->Color(0, 0, 0));
            }
        }
    }
}

void Plasma(FastLED_NeoMatrix *matrix, int16_t x, int16_t y, EffectSettings *settings)
{
    static double time = 0;
    uint16_t matrixWidth = matrix->width();
    uint16_t matrixHeight = matrix->height();

    for (uint16_t i = 0; i < matrixWidth; i++)
    {
        for (uint16_t j = 0; j < matrixHeight; j++)
        {
            uint8_t value = sin8(i * 10 + time) + sin8(j * 10 + time / 2) + sin8((i + j) * 10 + time / 3) / 3;
            CRGB color = ColorFromPalette(settings->palette, value, 255, settings->blend ? LINEARBLEND : NOBLEND);
            matrix->drawPixel(x + i, y + j, color);
        }
    }
    time += settings->speed;
}

struct MatrixColumn
{
    int16_t position; // "下落"像素的Y位置
    CRGB color;       // 像素的颜色
};

void Matrix(FastLED_NeoMatrix *matrix, int16_t x, int16_t y, EffectSettings *settings)
{
    static uint32_t lastMove = 0;
    uint16_t matrixWidth = matrix->width();
    uint16_t matrixHeight = matrix->height();

    // 从调色板中获取颜色
    static CRGB spawnColor = CRGB(175, 255, 175);
    static CRGB trailColor = CRGB(27, 130, 39);

    static uint8_t intensity = 8; // 调整以管理新"水滴"的频率

    // 创建一个静态矩阵来保存每个像素的状态
    static CRGB ledState[32][8];// 注意：这里可能需要动态分配，但为了简化保持固定大小

    uint8_t baseSpeed = 180;                            // 速度计算的基础值
    uint8_t speed = baseSpeed - (settings->speed * 15); // 根据设置调整速度

    uint8_t fadeSpeed = 100;                        // 淡出计算的值
    uint8_t fade = map(fadeSpeed, 0, 255, 50, 250); // 等于轨迹大小

    // 根据速度更新动画
    if (millis() - lastMove >= speed)
    {
        lastMove = millis();

        // 向下移动8位并更新ledState数组
        for (uint16_t i = 0; i < matrixWidth; i++)
        {
            for  (uint16_t j = matrixHeight - 1; j > 0 && j < 8; j--)
            {
                if (j < 8 && j > 0) {
                    ledState[i][j] = ledState[i][j - 1];
                }
            }
        }

        // 淡出顶行并生成新像素
        for (uint16_t i = 0; i < matrixWidth && i < 32; i++)
        {
            if (ledState[i][0] == spawnColor)
            {
                ledState[i][0] = trailColor;
            }
            else
            {
                ledState[i][0].fadeToBlackBy(fade);
            }

            // 随机生成新像素
            if (random8() < intensity)
            {
                ledState[i][0] = spawnColor;
            }
        }
    }

    // 始终绘制当前状态
    for (uint16_t i = 0; i < matrixWidth && i < 32; i++)
      {
          for (uint16_t j = 0; j < matrixHeight && j < 8; j++)
        {
            matrix->drawPixel(x + i, y + j, ledState[i][j]);
        }
    }
}

void SwirlIn(FastLED_NeoMatrix *matrix, int16_t x, int16_t y, EffectSettings *settings)
{
    static uint32_t lastUpdate = 0;
    static uint16_t angle = 0;
    uint16_t matrixWidth = matrix->width();
    uint16_t matrixHeight = matrix->height();
    if (millis() - lastUpdate > 100 - settings->speed * 10)
    {
        lastUpdate = millis();
        angle += 4;
    }

    float centerX = matrixWidth / 2.0;
    float centerY = matrixHeight / 2.0;

    for (uint16_t i = 0; i < matrixWidth; i++) {
        for (uint16_t j = 0; j < matrixHeight; j++) {
            float xDiff = 16 - i;
            float yDiff = 4 - j;
            uint16_t dist = sqrt(xDiff * xDiff + yDiff * yDiff);
            uint8_t hue = map(dist, 0, sqrt(16 * 16 + 4 * 4), 0, 255) + angle;
            CRGB color = ColorFromPalette(settings->palette, hue, 255, settings->blend ? LINEARBLEND : NOBLEND);
            matrix->drawPixel(x + i, y + j, color);
        }
    }
}

void SwirlOut(FastLED_NeoMatrix *matrix, int16_t x, int16_t y, EffectSettings *settings)
{
    static uint32_t lastUpdate = 0;
    static uint16_t angle = 0;
    uint16_t matrixWidth = matrix->width();
    uint16_t matrixHeight = matrix->height();

    if (millis() - lastUpdate > 100 - settings->speed * 10)
    {
        lastUpdate = millis();
        angle += 4;
    }
    float centerX = matrixWidth / 2.0;
    float centerY = matrixHeight / 2.0;

    for (uint16_t i = 0; i < matrixWidth; i++) {
        for (uint16_t j = 0; j < matrixHeight; j++) {
            float xDiff = centerX - i;
            float yDiff = centerY - j;
            uint16_t dist = sqrt(xDiff * xDiff + yDiff * yDiff);
            uint8_t hue = 255 - map(dist, 0, sqrt(centerX * centerX + centerY * centerY), 0, 255) + angle;
            CRGB color = ColorFromPalette(settings->palette, hue, 255, settings->blend ? LINEARBLEND : NOBLEND);
            matrix->drawPixel(x + i, y + j, color);
        }
    }
}

void ColorWaves(FastLED_NeoMatrix *matrix, int16_t x, int16_t y, EffectSettings *settings){
    uint16_t matrixWidth = matrix->width();
    uint16_t matrixHeight = matrix->height();
    
    if (matrixWidth == 0) return; // 防止除零错误
    // 将调色板颜色映射到0-255
    float colorIndex = 255.0 / (matrixWidth - 1);
      for (uint16_t i = 0; i < matrixWidth; i++) {
          for (uint16_t j = 0; j < matrixHeight; j++) {
            // 使用列位置、时间和速度计算调色板索引
            uint8_t paletteIndex = ((uint8_t)(i * colorIndex + millis() * settings->speed / 100)) % 256;
            // 从调色板获取颜色
            CRGB color = ColorFromPalette(settings->palette, paletteIndex, 255, settings->blend ? LINEARBLEND : NOBLEND);
            matrix->drawPixel(x + i, y + j, color);
        }
    }
}

#define MAX_BRIGHTNESS 255
#define FADE_RATE 0.02

struct Particle{
    CRGB color;
    float brightness;
};

Particle stars[32][8]; // 创建一个缓冲区来存储LED的状态

void TwinklingStars(FastLED_NeoMatrix *matrix, int16_t x, int16_t y, EffectSettings *settings){
    static uint32_t lastUpdate = 0;
    uint16_t matrixWidth = matrix->width();
    uint16_t matrixHeight = matrix->height();

    // 每帧淡出所有LED
    for (uint16_t i = 0; i < matrixWidth && i < 32; i++){
          for (uint16_t j = 0; j < matrixHeight && j < 8; j++){
               // 这里需要修改stars数组的定义以适应动态尺寸
              // 为简化起见，保持原逻辑但添加边界检查
              if (i < 32 && j < 8) {
                stars[i][j].brightness -= 0.01;
                if (stars[i][j].brightness < 0)
                    stars[i][j].brightness = 0;
                if (stars[i][j].brightness > 0.8)
                    matrix->drawPixel(x + i, y + j, stars[i][j].color.nscale8_video(stars[i][j].brightness * 255));
            }
        }
    }

    // 每帧随机闪烁新星星
    if (millis() - lastUpdate > (uint32_t)1000 / settings->speed) {
        lastUpdate = millis();
        uint8_t numStars = random(1, 5); // 每帧创建1-5颗新星星
        for (uint8_t i = 0; i < numStars; i++) {
            uint16_t starX = random(matrixWidth);
            uint16_t starY = random(matrixHeight);
              // 确保在数组范围内
              if (starX < 32 && starY < 8) {
                // 星星颜色 - 改变饱和度和明度以获得蓝色和白色的色调
                stars[starX][starY].color = ColorFromPalette(settings->palette, random8(), 255, settings->blend ? LINEARBLEND : NOBLEND);
                stars[starX][starY].brightness = 1.0;
                matrix->drawPixel(x + starX, y + starY, stars[starX][starY].color);
            }
        }
    }
}

// ######## 凝视之眼 ############

int blinkIndex[] = {1, 2, 3, 4, 3, 2, 1};
int blinkCountdown = 60;
int gazeCountdown = 30;
int gazeFrames = 5;
int eyeX = 9;
int eyeY = 3;
int newX = 9;
int newY = 3;
int dX = 6;
int dY = 0;
int PET_MOOD = 0;

uint16_t eye[5][64] = {
    {0, 0, 65535, 65535, 65535, 65535, 0, 0, 0, 65535, 65535, 65535, 65535, 65535, 65535, 0, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 0, 65535, 65535, 65535, 65535, 65535, 65535, 0, 0, 0, 65535, 65535, 65535, 65535, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 65535, 65535, 65535, 65535, 65535, 65535, 0, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 0, 65535, 65535, 65535, 65535, 65535, 65535, 0, 0, 0, 65535, 65535, 65535, 65535, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 65535, 65535, 65535, 65535, 0, 0, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 0, 65535, 65535, 65535, 65535, 65535, 65535, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 65535, 65535, 65535, 65535, 0, 0, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 65535, 0, 65535, 65535, 65535, 65535, 65535, 65535, 0, 0, 0, 0, 65535, 65535, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 65535, 0, 0, 0, 0, 0, 0, 65535, 0, 65535, 65535, 65535, 65535, 65535, 65535, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};

void LookingEyes(FastLED_NeoMatrix *matrix, int16_t x, int16_t y, EffectSettings *settings){
    if (blinkCountdown < sizeof(blinkIndex) / sizeof(blinkIndex[0]) - 1){
        matrix->drawRGBBitmap(6 + x, 0 + y, eye[blinkIndex[blinkCountdown]], 8, 8);
        matrix->drawRGBBitmap(18 + x, 0 + y, eye[blinkIndex[blinkCountdown]], 8, 8);
    }
    else {
        matrix->drawRGBBitmap(6 + x, 0 + y, eye[0], 8, 8);
        matrix->drawRGBBitmap(18 + x, 0 + y, eye[0], 8, 8);
    }

    blinkCountdown = blinkCountdown - 0.1;
    if (blinkCountdown == 0){
        blinkCountdown = random(60, 350);
    }

    if (gazeCountdown <= gazeFrames) {
        gazeCountdown -= 0.5;
        matrix->fillRect(newX - (dX * gazeCountdown / gazeFrames) + 6 + x, newY - (dY * gazeCountdown / gazeFrames) + y, 2, 2, 0);
        matrix->fillRect(newX - (dX * gazeCountdown / gazeFrames) + 18 + x, newY - (dY * gazeCountdown / gazeFrames) + y, 2, 2, 0);
        if (gazeCountdown == 0){
            eyeX = newX;
            eyeY = newY;
            do{
                switch (PET_MOOD)
                {
                case 0:
                    newX = random(0, 6);
                    newY = random(0, 6);
                    dX = newX - 4;
                    dY = newY - 4;
                    break;
                case 1:
                    newX = random(0, 7);
                    newY = random(0, 7);
                    dX = newX - 3;
                    dY = newY - 3;
                    break;
                case 2:
                    newX = random(1, 7);
                    newY = random(1, 4);
                    dX = newX - 3;
                    dY = newY - 3;
                    break;
                case 3:
                    newX = random(0, 7);
                    newY = random(3, 7);
                    dX = newX - 3;
                    dY = newY - 3;
                    break;
                }
            } while (((dX * dX + dY * dY) <= 3));
            dX = newX - eyeX;
            dY = newY - eyeY;
            gazeFrames = random(15, 40);
            gazeCountdown = random(gazeFrames, 120);
        }
    }
    else{
        gazeCountdown -= 0.5;
        matrix->fillRect(eyeX + 6 + x, eyeY + y, 2, 2, 0);
        matrix->fillRect(eyeX + 18 + x, eyeY + y, 2, 2, 0);
    }
}

// ######## Snake ############
#define MAX_SNAKE_LENGTH 64
#define INITIAL_SNAKE_LENGTH 2
#define SNAKE_SPEED 60

struct Point{
    int16_t x, y;
    uint8_t colorIndex; // 为每个段添加颜色索引
};

Point snake[MAX_SNAKE_LENGTH];
bool shouldMove[MAX_SNAKE_LENGTH]; // 新数组用于跟踪每个段是否应该移动
uint8_t snakeLength = INITIAL_SNAKE_LENGTH;
uint8_t snakeDirection = 0; // 0=上, 1=右, 2=下, 3=左
uint32_t lastUpdate = 0;
bool isGameOver = false;
Point apple;
uint8_t colorIndex = 0;

bool willCollide(int16_t x, int16_t y){
    // 检查给定位置是否与蛇身碰撞
    for (uint8_t i = 1; i < snakeLength; i++){
        if (x == snake[i].x && y == snake[i].y){
            return true;
        }
    }
    return false;
}

void updateDirection(){
    // 简单策略向苹果移动
    if (snakeDirection % 2 == 0){ // 当前垂直移动
        // 仅当蛇与苹果水平对齐时才改变方向
        if (apple.y == snake[0].y){
            if (apple.x > snake[0].x && snakeDirection != 3){                       // 如果当前向右移动，则防止向左移动
                snakeDirection = 1; // 向右移动
            }
            else if (apple.x < snake[0].x && snakeDirection != 1){                       // 如果当前向左移动，则防止向右移动
                snakeDirection = 3; // 向左移动
            }
        }
    }
    else { // 当前水平移动
        // 仅当蛇与苹果垂直对齐时才改变方向
        if (apple.x == snake[0].x) {
            if (apple.y > snake[0].y && snakeDirection != 0) {                       // 如果当前向下移动，则防止向上移动
                snakeDirection = 2; // 向下移动
            }
            else if (apple.y < snake[0].y && snakeDirection != 2){                       // 如果当前向上移动，则防止向下移动
                snakeDirection = 0; // 向上移动
            }
        }
    }
    // 预测蛇头的下一个位置
    Point nextPos = snake[0];
    if (snakeDirection == 0){
        nextPos.y--;
    }
    else if (snakeDirection == 1){
        nextPos.x++;
    }
    else if (snakeDirection == 2){
        nextPos.y++;
    }
    else if (snakeDirection == 3) {
        nextPos.x--;
    }
    // 检查下一个位置是否与蛇身碰撞
    for (uint8_t i = 1; i < snakeLength; i++){
        if (nextPos.x == snake[i].x && nextPos.y == snake[i].y){            
            if (snakeDirection % 2 == 0) {  // 如果蛇垂直移动，尝试左转或右转           
                if (snakeDirection != 1 && snake[0].x + 1 < 32 && !willCollide(snake[0].x + 1, snake[0].y)){
                    snakeDirection = 1; // 右转
                }
                else if (snakeDirection != 3 && snake[0].x - 1 >= 0 && !willCollide(snake[0].x - 1, snake[0].y)){
                    snakeDirection = 3; // 左转
                }
            }
            else { // 如果蛇水平移动，尝试向上或向下转
                if (snakeDirection != 0 && snake[0].y + 1 < 8 && !willCollide(snake[0].x, snake[0].y + 1)){
                    snakeDirection = 2; // 向下转
                }
                else if (snakeDirection != 2 && snake[0].y - 1 >= 0 && !willCollide(snake[0].x, snake[0].y - 1)){
                    snakeDirection = 0; // 向上转
                }
            }
        }
    }
}

void SnakeGame(FastLED_NeoMatrix *matrix, int16_t x, int16_t y, EffectSettings *settings){
    if (isGameOver){
        for (uint8_t i = 0; i < snakeLength; i++) {
            snake[i] = {0, i};
            shouldMove[i] = true; // 所有段最初都应该移动
        }
        snakeDirection = 1; // 开始向右移动
        isGameOver = false;
        snakeLength = INITIAL_SNAKE_LENGTH;
        apple = {(int16_t)random(32), (int16_t)random(8)}; // 在随机位置生成苹果
                                                           // 初始化每个段的颜色索引
        for (uint8_t i = 0; i < snakeLength; i++){
            snake[i].colorIndex = colorIndex;
        }
    }
    if (millis() - lastUpdate > 150 - settings->speed * 10){
        lastUpdate = millis();
        // 更新方向
        updateDirection();
        if (snake[0].x == apple.x && snake[0].y == apple.y) {
            if (snakeLength < MAX_SNAKE_LENGTH) {
                snake[snakeLength] = apple;      // 添加新的尾段
                shouldMove[snakeLength] = false; // 新段最初不应移动
                snakeLength++;
            }
            apple = {(int16_t)random(32), (int16_t)random(8)}; // 生成新苹果
        }
        // 移动蛇
        for (uint8_t i = snakeLength - 1; i > 0; i--) {
            if (shouldMove[i]){
                snake[i] = snake[i - 1];
            }
            else {
                shouldMove[i] = true; // 新段应从下一帧开始移动
            }
        }
        // 根据方向更新头部位置
        if (snakeDirection == 0){
            snake[0].y--;
        }
        else if (snakeDirection == 1) {
            snake[0].x++;
        }
        else if (snakeDirection == 2){
            snake[0].y++;
        }
        else if (snakeDirection == 3){
            snake[0].x--;
        }

        // 检查墙壁碰撞并环绕
        if (snake[0].x < 0){
            snake[0].x = 32 - 1;
            colorIndex = (colorIndex + 10) % 255;
            snake[0].colorIndex = colorIndex; // 更新头部段的颜色索引
        }
        else if (snake[0].x >= 32){
            snake[0].x = 0;
            colorIndex = (colorIndex + 10) % 255;
            snake[0].colorIndex = colorIndex; // 更新头部段的颜色索引
        }
        else if (snake[0].y < 0){
            snake[0].y = 8 - 1;
            colorIndex = (colorIndex + 10) % 255;
            snake[0].colorIndex = colorIndex; // 更新头部段的颜色索引
        }
        else if (snake[0].y >= 8) {
            snake[0].y = 0;
            colorIndex = (colorIndex + 10) % 255;
            snake[0].colorIndex = colorIndex; // 更新头部段的颜色索引
        }

        // 检查自身碰撞
        for (uint8_t i = 1; i < snakeLength; i++){
            if (snake[0].x == snake[i].x && snake[0].y == snake[i].y) {
                isGameOver = true;
            }
        }
    }
    // 绘制蛇
    for (uint8_t i = 0; i < snakeLength; i++) {
        CRGB color = ColorFromPalette(settings->palette, snake[i].colorIndex, 255, settings->blend ? LINEARBLEND : NOBLEND);
        matrix->drawPixel(x + snake[i].x, y + snake[i].y, color);
    }
    // 绘制苹果
    matrix->drawPixel(x + apple.x, y + apple.y, matrix->Color(255, 0, 0));
}

// ######## 烟花 ############
struct Firework{
    float x, y;
    uint8_t life;
    bool exploded;
    CRGB color;
    uint16_t peak;
    float speed; // 为每个烟花添加速度变量
};

#define MAX_FIREWORKS 5
Firework fireworks[MAX_FIREWORKS];
uint32_t lastFireworkTime = 0;
uint32_t fireworkInterval = 350; // 新烟花之间的毫秒数

void Fireworks(FastLED_NeoMatrix *matrix, int16_t x, int16_t y, EffectSettings *settings){
    // 如果经过足够的时间则生成新烟花
    if (millis() - lastFireworkTime >= 1000 / fireworkInterval && random(100) < 50) { // 50%概率生成烟花
        for (uint8_t i = 0; i < MAX_FIREWORKS; i++) {
            if (fireworks[i].life == 0) { // 查找未使用的烟花
                fireworks[i].x = random(32);
                fireworks[i].y = 8 - 1;
                fireworks[i].life = 255;
                fireworks[i].exploded = false;
                fireworks[i].color = CRGB::White;           // 未爆炸的烟花是白色的
                fireworks[i].peak = random(1, 5);           // 为烟花设置随机峰值高度
                fireworks[i].speed = settings->speed * 0.5; // 为烟花设置速度
                lastFireworkTime = millis();
                break;
            }
        }
    }

    // 移动、爆炸和淡出烟花
    for (uint8_t i = 0; i < MAX_FIREWORKS; i++){
        if (fireworks[i].life > 0){
            fireworks[i].life -= 5 * settings->speed; // 每帧减少5点生命值
            if (fireworks[i].y > fireworks[i].peak && !fireworks[i].exploded){
                fireworks[i].y -= fireworks[i].speed; // 按速度向上移动烟花
            }
            else{
                fireworks[i].exploded = true;
                fireworks[i].color = ColorFromPalette(settings->palette, random8(), 255, settings->blend ? LINEARBLEND : NOBLEND); // 爆炸的烟花有随机颜色
            }
            matrix->drawPixel(x + fireworks[i].x, y + fireworks[i].y, fireworks[i].color);
            // 在烟花周围绘制几个像素以模拟爆炸
            if (fireworks[i].exploded){
                if (fireworks[i].x > 0)
                    matrix->drawPixel(x + fireworks[i].x - 1, y + fireworks[i].y, fireworks[i].color);
                if (fireworks[i].x < 32 - 1)
                    matrix->drawPixel(x + fireworks[i].x + 1, y + fireworks[i].y, fireworks[i].color);
                if (fireworks[i].y > 0)
                    matrix->drawPixel(x + fireworks[i].x, y + fireworks[i].y - 1, fireworks[i].color);
                if (fireworks[i].y < 8 - 1)
                    matrix->drawPixel(x + fireworks[i].x, y + fireworks[i].y + 1, fireworks[i].color);
            }
        }
    }
}

// ######## 涟漪 ############

#define RIPPLE_SIZE 30

struct Ripple{
    uint16_t x, y;
    float life;
    CRGB color;
};

Ripple ripple;

void RippleEffect(FastLED_NeoMatrix *matrix, int16_t x, int16_t y, EffectSettings *settings){
    // 如果涟漪已完成，在随机位置生成新的
    if (ripple.life > RIPPLE_SIZE)
    {
        ripple.x = random(32);
        ripple.y = random(8);
        ripple.life = 0;
        ripple.color = ColorFromPalette(settings->palette, random(255), 255, settings->blend ? LINEARBLEND : NOBLEND); // 随机颜色，饱和度和明度全满
    }

    // 应用伪模糊
    for (uint16_t i = 0; i < 32; i++)
    {
        for (uint16_t j = 0; j < 8; j++)
        {
            tempLeds[i][j].fadeToBlackBy(45);
        }
    }

    // 绘制涟漪
    for (uint16_t i = 0; i < 32; i++)
    {
        for (uint16_t j = 0; j < 8; j++)
        {
            // 计算到涟漪中心的距离
            uint16_t dx = abs(i - ripple.x);
            uint16_t dy = abs(j - ripple.y);
            uint16_t dist = sqrt(dx * dx + dy * dy);

            // 如果此像素在涟漪环上，则着色
            if (dist >= ripple.life && dist < ripple.life + 2)
            {
                tempLeds[i][j] = ripple.color;
            }

            // 将临时LED应用到实际矩阵
            matrix->drawPixel(x + i, y + j, tempLeds[i][j]);
        }
    }

    // 增加涟漪大小
    ripple.life += settings->speed * 0.5;
}

// ######## 等离子云 ############

void PlasmaCloudEffect(FastLED_NeoMatrix *matrix, int16_t x, int16_t y, EffectSettings *settings){
    static float plasmaTime = 0;
    static float hueShift = 0;
    // 对于每个像素，根据其位置和当前时间计算噪声值
    for (uint16_t i = 0; i < 32; i++)
    {
        for (uint16_t j = 0; j < 8; j++)
        {
            float noise = inoise8(i * 16, j * 16, plasmaTime);
            uint8_t hue = noise * 255 / 1024 + hueShift; // 将噪声值映射到色调(0-255)并添加hueShift
            CRGB color = ColorFromPalette(settings->palette, hue, 255, settings->blend ? LINEARBLEND : NOBLEND);
            matrix->drawPixel(x + i, y + j, color);
        }
    }

    // 增加时间以动画化等离子云
    plasmaTime += settings->speed;

    // 增加hueShift以随时间逐渐改变颜色
    hueShift += settings->speed / 5;
}

void CheckerboardEffect(FastLED_NeoMatrix *matrix, int16_t x, int16_t y, EffectSettings *settings){
    static float colorIndex1 = 0;
    static float colorIndex2 = 0;
    CRGB color1 = ColorFromPalette(settings->palette, colorIndex1, 255, settings->blend ? LINEARBLEND : NOBLEND);
    CRGB color2 = ColorFromPalette(settings->palette, colorIndex2, 255, settings->blend ? LINEARBLEND : NOBLEND);

    // 对于每个像素，检查其x和y坐标是否都为偶数或都为奇数
    for (uint16_t i = 0; i < 32; i++){
        for (uint16_t j = 0; j < 8; j++)
        {
            if ((i % 2 == 0 && j % 2 == 0) || (i % 2 != 0 && j % 2 != 0))
            {
                matrix->drawPixel(x + i, y + j, color1);
            }
            else
            {
                matrix->drawPixel(x + i, y + j, color2);
            }
        }
    }

    // 增加colorIndex以随时间改变颜色
    colorIndex1 += settings->speed * 0.6;
    colorIndex2 += settings->speed;
}

void RadarEffect(FastLED_NeoMatrix *matrix, int16_t x, int16_t y, EffectSettings *settings){
    static float beamAngle = 0;
    // 淡出LED的先前状态
    for (uint16_t i = 0; i < 32; i++)
    {
        for (uint16_t j = 0; j < 8; j++)
        {
            tempLeds[i][j].fadeToBlackBy(20);
        }
    }

    // 绘制光束
    for (uint8_t r = 0; r <= max(32, 8); r++)
    {
        uint16_t i = 16 + r * (cos8(beamAngle) - 128) / 128.0;
        uint16_t j = 4 - r * (sin8(beamAngle) - 128) / 128.0;
        if (i < 32 && j < 8)
        {
            tempLeds[i][j] = ColorFromPalette(settings->palette, beamAngle, 255, settings->blend ? LINEARBLEND : NOBLEND);
        }
    }

    // 将临时LED数组复制到实际矩阵
    for (uint16_t i = 0; i < 32; i++)
    {
        for (uint16_t j = 0; j < 8; j++)
        {
            matrix->drawPixel(x + i, y + j, tempLeds[i][j]);
        }
    }

    // 增加光束角度
    beamAngle += settings->speed;
}

// ######## Balls ############
#define PADDLE_HEIGHT 3 // 球拍的高度
#define BALL_SIZE 1     // 球的大小

struct Paddle{
    int y;  // 球拍的Y位置
    int dy; // 球拍的速度
};

struct Ball{
    int x, y;   // 球的位置
    int dx, dy; // 球的速度
};

void PingPongEffect(FastLED_NeoMatrix *matrix, int16_t x, int16_t y, EffectSettings *settings){

    static Paddle paddle1 = {8 / 2, 1};       // 左侧的球拍
    static Paddle paddle2 = {8 / 2, -1};      // 右侧的球拍
    static Ball ball = {32 / 2, 8 / 2, 1, 1}; // 矩阵中央的球
    static uint32_t lastUpdate = 0;
    // 移动球拍

    if (millis() - lastUpdate > 150 - settings->speed * 10) {
        lastUpdate = millis();
        paddle1.y += paddle1.dy;
        paddle2.y += paddle2.dy;

        // 如果球拍到达顶部或底部边缘，改变其方向
        if (paddle1.y <= 0 || paddle1.y + PADDLE_HEIGHT >= 8)
        {
            paddle1.dy = -paddle1.dy;
        }
        if (paddle2.y <= 0 || paddle2.y + PADDLE_HEIGHT >= 8)
        {
            paddle2.dy = -paddle2.dy;
        }

        // 移动球
        ball.x += ball.dx;
        ball.y += ball.dy;

        // 如果球到达顶部或底部边缘，改变其方向
        if (ball.y <= 0 || ball.y + BALL_SIZE >= 8)
        {
            ball.dy = -ball.dy;
        }

        // 如果球在未击中球拍的情况下到达左或右边缘，重新开始游戏
        if ((ball.x < 0 && (ball.y < paddle1.y || ball.y > paddle1.y + PADDLE_HEIGHT)) ||
            (ball.x + BALL_SIZE > 32 && (ball.y < paddle2.y || ball.y > paddle2.y + PADDLE_HEIGHT)))
        {
            ball.x = 32 / 2; // 重置球位置
            ball.y = 8 / 2;
            ball.dx = 1; // 重置球方向
            ball.dy = 1;
        }

        // 如果球到达球拍，改变其方向
        if (ball.x <= 0 && ball.y >= paddle1.y && ball.y < paddle1.y + PADDLE_HEIGHT)
        {
            ball.dx = -ball.dx;
        }
        if (ball.x + BALL_SIZE >= 32 && ball.y >= paddle2.y && ball.y < paddle2.y + PADDLE_HEIGHT)
        {
            ball.dx = -ball.dx;
        }
    }
    // 绘制球拍和球
    for (int i = 0; i < PADDLE_HEIGHT; i++)
    {
        matrix->drawPixel(x, y + paddle1.y + i, matrix->Color(255, 255, 255));
        matrix->drawPixel(x + 32 - 1, y + paddle2.y + i, matrix->Color(255, 255, 255));
    }
    for (int i = 0; i < BALL_SIZE; i++)
    {
        matrix->drawPixel(x + ball.x, y + ball.y + i, matrix->Color(255, 0, 0));
    }
}

// ######## Bricks ############
#define PADDLE_WIDTH 3 // 球拍的宽度
#define BALL_SIZE 1    // 球的大小
#define BRICK_32 16    // 一行中的砖块数量
#define BRICK_8 3      // 砖块8的数量

struct BricksPaddle{
    int x;  // 球拍的X位置
    int dx; // 球拍的速度
};

struct BricksBall{
    int x, y;   // 球的位置
    int dx, dy; // 球的速度
};

bool bricks[BRICK_8][BRICK_32]; // 砖块的状态

void resetBricks(){
    for (int i = 0; i < BRICK_8; i++)
    {
        for (int j = 0; j < BRICK_32; j++)
        {
            bricks[i][j] = true;
        }
    }
}

bool bricksRemain(){
    for (int i = 0; i < BRICK_8; i++)
    {
        for (int j = 0; j < BRICK_32; j++)
        {
            if (bricks[i][j])
            {
                return true;
            }
        }
    }
    return false;
}

void BrickBreakerEffect(FastLED_NeoMatrix *matrix, int16_t x, int16_t y, EffectSettings *settings){
    static BricksPaddle paddle = {32 / 2, 1};       // 矩阵中央的球拍
    static BricksBall ball = {32 / 2, 8 / 2, 1, 1}; // 矩阵中央的球

    // 初始化砖块
    static bool firstTime = true;
    if (firstTime)
    {
        for (int i = 0; i < BRICK_8; i++)
        {
            for (int j = 0; j < BRICK_32; j++)
            {
                bricks[i][j] = true; // 所有砖块在开始时都存在
            }
        }
        firstTime = false;
    }

    static uint32_t lastUpdate = 0;
    if (millis() - lastUpdate > 150 - settings->speed * 10)
    {
        lastUpdate = millis();

        // 移动球
        ball.x += ball.dx;
        ball.y += ball.dy;

        // 移动球拍
        paddle.x = ball.x - 1;

        // 如果球拍到达左或右边缘，改变其方向
        if (paddle.x <= 0 || paddle.x + PADDLE_WIDTH >= 32)
        {
            paddle.dx = -paddle.dx;
        }

        // 如果球到达顶部、底部、左或右边缘，改变其方向
        if (ball.x <= 0 || ball.x + BALL_SIZE >= 32)
        {
            ball.dx = -ball.dx;
        }
        if (ball.y <= 0 || ball.y + BALL_SIZE >= 8)
        {
            ball.dy = -ball.dy;
        }

        for (int i = 0; i < BRICK_8; i++)
        {
            for (int j = 0; j < BRICK_32; j++)
            {
                if (bricks[i][j] && ball.y == i && ball.x >= j * (32 / BRICK_32) && ball.x < (j + 1) * (32 / BRICK_32))
                {
                    bricks[i][j] = false;
                    ball.dy = -ball.dy;
                }
            }
        }

        // 如果没有砖块剩余，重置砖块
        if (!bricksRemain())
        {
            resetBricks();
        }
    }
    // 绘制球拍、球和砖块
    for (int i = 0; i < PADDLE_WIDTH; i++)
    {
        matrix->drawPixel(x + paddle.x + i, y + 8 - 1, matrix->Color(255, 255, 255));
    }
    for (int i = 0; i < BALL_SIZE; i++)
    {
        matrix->drawPixel(x + ball.x, y + ball.y + i, matrix->Color(255, 0, 0));
    }
    for (int i = 0; i < BRICK_8; i++)
    {
        for (int j = 0; j < BRICK_32; j++)
        {
            if (bricks[i][j])
            {
                matrix->drawPixel(x + j * (32 / BRICK_32), y + i, matrix->Color(0, 0, 255));
            }
        }
    }
}

void MovingLine(FastLED_NeoMatrix *matrix, int16_t x, int16_t y, EffectSettings *settings){
    static int16_t linePosition = 0; // 线的起始位置
    static int8_t direction = 1;     // 线移动的方向

    // 控制线的速度
    static uint32_t lastUpdate = 0;
    if (millis() - lastUpdate > 100 - settings->speed * 10){
        lastUpdate = millis();

        // 移动线
        linePosition += direction;
        if (linePosition <= 0 || linePosition + 1 >= 8){
            direction = -direction;
        }
        colorIndex += 1;
    }

    // 绘制线
    for (int16_t i = 0; i < 1; i++){
        for (uint16_t j = 0; j < 32; j++){
            matrix->drawPixel(x + j, y + linePosition + i, ColorFromPalette(settings->palette, colorIndex, 255, settings->blend ? LINEARBLEND : NOBLEND));
        }
    }
}

void Fade(FastLED_NeoMatrix *matrix, int16_t x, int16_t y, EffectSettings *settings){
    static uint8_t hue = 0; // 8的颜色的色调
    // 根据速度改变8的颜色
    hue += settings->speed;
    // 使用基于调色板的淡出颜色绘制8

    for (int16_t i = 8 - 1; i >= 0; i--){
        for (uint16_t j = 0; j < 32; j++){
            CRGB color = ColorFromPalette(settings->palette, hue + (i * 256 / 8), 255, settings->blend ? LINEARBLEND : NOBLEND);
            matrix->drawPixel(x + j, y + i, color);
        }
    }
}

Effect effects[] = {
    {"Fade", Fade, EffectSettings(1, RainbowColors_p, true)},                             // 褪色
    {"MovingLine", MovingLine, EffectSettings(1, RainbowColors_p, true)},                 // 移动线
    {"BrickBreaker", BrickBreakerEffect, EffectSettings()},                               // 砖块
    {"PingPong", PingPongEffect, EffectSettings(8, RainbowColors_p, true)},                 // 乒乓
    {"Radar", RadarEffect, EffectSettings(1, RainbowColors_p, true)},                       // 雷达
    {"Checkerboard", CheckerboardEffect, EffectSettings(1, RainbowColors_p, true)},         // 棋盘
    {"Fireworks", Fireworks, EffectSettings(1, RainbowColors_p)},                           // 烟花
    {"PlasmaCloud", PlasmaCloudEffect, EffectSettings(3, RainbowColors_p, true)},           //  plasma云
    {"Ripple", RippleEffect, EffectSettings(3, RainbowColors_p, true)},                       // 涟漪
    {"Snake", SnakeGame, EffectSettings(3, RainbowColors_p, true)},                         // 贪吃蛇
    {"Pacifica", Pacifica, EffectSettings(3, OceanColors_p, true)},                         //  太平洋
    {"TheaterChase", TheaterChase, EffectSettings(3, RainbowColors_p, true)},              // 剧场追逐      
    {"Plasma", Plasma, EffectSettings(2, RainbowColors_p, true)},                         //等离子  
    {"Matrix", Matrix, EffectSettings(8, ForestColors_p, false)},                           //矩阵
    {"SwirlIn", SwirlIn, EffectSettings(5, RainbowColors_p, true)},                         //漩涡进入
    {"SwirlOut", SwirlOut, EffectSettings(5, RainbowColors_p, true)},                       //漩涡退出
    {"LookingEyes", LookingEyes, EffectSettings()},                                         //👀
    {"TwinklingStars", TwinklingStars, EffectSettings(4, OceanColors_p, true)},             //星光
    {"ColorWaves", ColorWaves, EffectSettings(5, RainbowColors_p, true)}};                    //颜色波动

// ######## 辅助函数 ############

void callEffect(FastLED_NeoMatrix *matrix, int16_t x, int16_t y, u_int8_t index){
    if (index > -1)
    {
        effects[index].func(matrix, x, y, &effects[index].settings);
    }
}

int getEffectIndex(String name){
    for (uint8_t i = 0; i < sizeof(effects) / sizeof(effects[0]); i++)
    {
        if (effects[i].name == name)
        {
            return i;
        }
    }
    return -1;
}

// 从LittleFS文件系统加载调色板
CRGBPalette16 loadPaletteFromLittleFS(String paletteName){
    File paletteFile = LittleFS.open("/PALETTES/" + paletteName + ".txt", "r");
    if (!paletteFile) {
        return RainbowColors_p; // 默认调色板
    }

    CRGBPalette16 palette = RainbowColors_p;
    String colorString;
    int i = 0;
    while (paletteFile.available() && i < 16){
        colorString = paletteFile.readStringUntil('\n');
        colorString.trim(); // 移除任何空白字符
        uint32_t colorValue = (uint32_t)strtol(colorString.c_str(), NULL, 16);
        palette[i] = CRGB(colorValue);
        i++;
    }
    paletteFile.close();
    return palette;
}

CRGBPalette16 getPalette(const JsonVariant &paletteVariant){
    if (paletteVariant.is<String>())
    {
        String palette = paletteVariant.as<String>();
        if (palette == "Cloud"){
            return CloudColors_p;
        }
        else if (palette == "Lava"){
            return LavaColors_p;
        }
        else if (palette == "Ocean"){
            return OceanColors_p;
        }
        else if (palette == "Forest"){
            return ForestColors_p;
        }
        else if (palette == "Stripe"){
            return RainbowStripeColors_p;
        }
        else if (palette == "Party"){
            return PartyColors_p;
        }
        else if (palette == "Heat"){
            return HeatColors_p;
        }
        else{
            return loadPaletteFromLittleFS(palette);
        }
    }
    else if (paletteVariant.is<JsonArray>()){
        CRGBPalette16 palette;
        JsonArray array = paletteVariant.as<JsonArray>();
        for (int i = 0; i < 16 && i < array.size(); i++){
            uint32_t colorValue = (uint32_t)strtol(array[i].as<String>().c_str(), NULL, 16);
            palette[i] = CRGB(colorValue);
        }
        return palette;
    }
    return RainbowColors_p; // 默认回退
}

void updateEffectSettings(u_int8_t index, String json){
    if (index != -1) {
        StaticJsonDocument<2048> doc;
        deserializeJson(doc, json);

        if (doc.containsKey("speed")) {
            effects[index].settings.speed = doc["speed"];
        }

        if (doc.containsKey("palette")){
            effects[index].settings.palette = getPalette(doc["palette"]);
        }

        if (doc.containsKey("blend")){
            effects[index].settings.blend = doc["blend"].as<bool>();
        }

        doc.clear();
    }
}

OverlayEffect getOverlay(String overlay){
    if (overlay.equalsIgnoreCase("drizzle")){
        return DRIZZLE;
    }
    else if (overlay.equalsIgnoreCase("rain")) {
        return RAIN;
    }
    else if (overlay.equalsIgnoreCase("snow")){
        return SNOW;
    }
    else if (overlay.equalsIgnoreCase("storm")){
        return STORM;
    }
    else if (overlay.equalsIgnoreCase("thunder")){
        return THUNDER;
    }
    else if (overlay.equalsIgnoreCase("frost")){
        return FROST;
    }
    else if (overlay.equalsIgnoreCase("clear")){
        return Effect_NONE;
    }
    else{
        Serial.print(F("无效效果: "));
        Serial.println(overlay);
        return Effect_NONE; // 返回适当默认值
    }
}

void EffectOverlay(FastLED_NeoMatrix *matrix, int16_t x, int16_t y, OverlayEffect effect){
    static CRGB leds[32][8] = {CRGB::Black}; // 初始化所有LED为黑色
    static int colorChanges[32][8] = {0};
    static bool lightning = false;                // 跟踪是否正在发生闪电
    static unsigned long lastLightningMillis = 0; // 存储上次闪电发生的时间
    static unsigned long lastUpdate[32][8] = {0}; // 存储每个LED的最后更新时间
    static int lightningDuration = 50;            // 闪电闪烁的持续时间(毫秒)
    static int updateFrame = 0;                   // 控制显示更新速率的计数器
    static int windFrame = 0;                     // 暴风雨期间风逻辑的附加变量
    static unsigned long lastIceUpdateMillis = 0; // 存储上次更新冰像素的时间
    static int fadeInterval = 10;                 // 每次淡出步骤的间隔(毫秒)

    // 处理闪电逻辑
    if (effect == THUNDER){
        if (random8() < 1){ // 闪电的概率
            lightning = true;
            lastLightningMillis = millis();
        }
        else if (lightning && (millis() - lastLightningMillis > lightningDuration)){
            lightning = false; // 闪电结束
        }
    }

    // 根据指定的效果生成天气效果
    int rainChance = (effect == STORM || effect == THUNDER ? 60 : (effect == DRIZZLE ? 15 : 50));
    CRGB color = (effect == DRIZZLE ? CHSV(160, 255, 230) : CHSV(160, 255, 200)); // 细雨用较浅的蓝色
    if (effect == RAIN || effect == STORM || effect == THUNDER || effect == DRIZZLE){
        if (random8() < rainChance){
            int randomColumn = random8(32);
            leds[randomColumn][0] = color;
        }
    }
    else if (effect == SNOW && random8() < 20) {
        int randomColumn = random8(32);
        leds[randomColumn][0] = CHSV(0, 0, 255); // 雪白色
    }

    // ICE效应逻辑
    if (effect == FROST){
        // 逐个检查每个LED并更新其状态
        for (int i = 0; i < 32; i++){
            for (int j = 0; j < 8; j++) {
                // 如果当前像素处于激活状态，则更新其颜色
                if (colorChanges[i][j] > 0){
                    leds[i][j] = ColorFromPalette(OceanColors_p, random8(), 255, LINEARBLEND);
                    colorChanges[i][j]++;
                    // 在达到MAX_COLOR_CHANGES次变化后关闭像素
                    if (colorChanges[i][j] > 6) {
                        colorChanges[i][j] = 0; // 重置此像素的计数器
                    }
                }
                if (colorChanges[i][j] == 0){
                    leds[i][j] = CRGB::Black;
                }            
            }
        }

        // 随机激活新像素
        if (random8() < 25) {
            int i = random8(32);
            int j = random8(8);
            // 仅当像素当前处于关闭状态时才激活新像素
            if (colorChanges[i][j] == 0){
                colorChanges[i][j] = 1;
                leds[i][j] = ColorFromPalette(OceanColors_p, random8(), 255, LINEARBLEND);
            }
        }
    }

    // 除“无”和“冰”之外的所有效果更新移动
    if (effect != Effect_NONE && effect != FROST && ++updateFrame >= (effect == SNOW ? 5 : 2)){
        for (int i = 0; i < 32; i++){
            for (int j = 7; j > 0; j--) {
                leds[i][j] = leds[i][j - 1];
            }
            leds[i][0] = CRGB::Black;
        }
        updateFrame = 0;
    }

    // 风暴和雷电的风逻辑
    if ((effect == STORM || effect == THUNDER) && ++windFrame >= 3){
        for (int j = 0; j < 8; j++){
            for (int i = 31; i > 0; i--){
                leds[i][j] = leds[i - 1][j];
            }
            leds[0][j] = CRGB::Black;
        }
        windFrame = 0;
    }

    // 绘制更新后的LED
    for (int i = 0; i < 32; i++){
        for (int j = 0; j < 8; j++){
            if (lightning && effect == THUNDER) {
                matrix->drawPixel(i + x, j + y, CHSV(0, 0, 255)); // 闪电效果
            }
            else if (leds[i][j]){
                matrix->drawPixel(i + x, j + y, leds[i][j]);
            }
        }
    }
}
