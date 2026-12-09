// 菜地墒情仪 · Pico Soil Monitor
// 原创：电容式土壤湿度 + 10 次滑动平均 + 干旱蜂鸣（10 分钟只叫一次）+ 开机标定
// 硬件：Pico，土壤传感器 GP26，OLED SDA=GP0 SCL=GP1，蜂鸣器 GP15，按键 GP14
// 依赖库：Adafruit SSD1306, Adafruit GFX

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <EEPROM.h>

#define OLED_W 128
#define OLED_H 64
#define SOIL_PIN 26
#define BUZZER_PIN 15
#define BTN_PIN 14

Adafruit_SSD1306 display(OLED_W, OLED_H, &Wire, -1);

const int DRY_THRESHOLD = 30;  // 低于 30% 算干
int wetValue = 800;            // 湿土 ADC（越湿越小，按实际标定）
int dryValue = 2800;           // 干土 ADC
int samples[10] = {0};
int sampleIdx = 0;
bool showRaw = false;
bool btnPressed = false;
unsigned long lastBeepMs = 0;
unsigned long lastReadMs = 0;

static int readSmoothed() {
  samples[sampleIdx] = analogRead(SOIL_PIN);
  sampleIdx = (sampleIdx + 1) % 10;
  long sum = 0;
  for (int i = 0; i < 10; i++) sum += samples[i];
  return (int)(sum / 10);
}

static int toPercent(int adc) {
  int p = (dryValue - adc) * 100 / (dryValue - wetValue);
  if (p < 0) p = 0;
  if (p > 100) p = 100;
  return p;
}

static void beepTwice() {
  for (int i = 0; i < 2; i++) {
    tone(BUZZER_PIN, 2000, 150);
    delay(250);
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);
  Wire.setSDA(0);
  Wire.setSCL(1);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  EEPROM.begin(512);
  int savedWet = 0, savedDry = 0;
  EEPROM.get(0, savedWet);
  EEPROM.get(4, savedDry);
  if (savedWet > 100 && savedDry > savedWet) { wetValue = savedWet; dryValue = savedDry; }

  // 开机按住按键 3 秒：先测湿土值，再测干土值，存入 flash
  if (digitalRead(BTN_PIN) == LOW) {
    display.setTextSize(1);
    display.setCursor(0, 20);
    display.println("标定模式：先插湿土");
    display.display();
    delay(3000);
    wetValue = analogRead(SOIL_PIN);
    display.clearDisplay();
    display.setCursor(0, 20);
    display.println("再插干土，3秒后保存");
    display.display();
    delay(3000);
    dryValue = analogRead(SOIL_PIN);
    EEPROM.put(0, wetValue);
    EEPROM.put(4, dryValue);
    EEPROM.commit();
  }
  for (int i = 0; i < 10; i++) samples[i] = analogRead(SOIL_PIN);
}

void loop() {
  unsigned long now = millis();
  if (now - lastReadMs < 5000) { delay(100); return; }
  lastReadMs = now;

  int adc = readSmoothed();
  int pct = toPercent(adc);

  if (digitalRead(BTN_PIN) == LOW && !btnPressed) {
    btnPressed = true;
    showRaw = !showRaw;
  } else if (digitalRead(BTN_PIN) == HIGH) {
    btnPressed = false;
  }

  if (pct < DRY_THRESHOLD && now - lastBeepMs > 600000) {
    lastBeepMs = now;
    beepTwice();
  }

  const char* verdict = pct < DRY_THRESHOLD ? "太干了，该浇水"
                        : pct > 80 ? "够湿，别浇了" : "正好";
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("菜地墒情");
  display.setTextSize(2);
  display.setCursor(0, 16);
  if (showRaw) {
    display.print("ADC ");
    display.println(adc);
  } else {
    display.print(pct);
    display.println("%");
  }
  display.setTextSize(1);
  display.setCursor(0, 44);
  display.println(verdict);
  display.display();
  Serial.printf("ADC %d 湿度 %d%% %s\n", adc, pct, verdict);
}
