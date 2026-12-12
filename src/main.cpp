#include <Arduino.h>
#include <Arduino_GFX_Library.h>

#include "hardware_config.h"

Arduino_RPiPicoSPI bus(hardware::Dc, hardware::Cs, hardware::Sck,
                      hardware::Mosi, hardware::UnusedMiso, spi0);
Arduino_ST7789 display(&bus, hardware::Reset, hardware::Rotation, true,
                       hardware::NativeWidth, hardware::NativeHeight,
                       hardware::ColumnOffset, hardware::RowOffset,
                       hardware::ColumnOffset, hardware::RowOffset);

constexpr uint16_t Black = 0x0000;
constexpr uint16_t White = 0xFFFF;
constexpr uint16_t Red = 0xF800;
constexpr uint16_t Green = 0x07E0;
constexpr uint16_t Blue = 0x001F;
constexpr uint16_t Yellow = 0xFFE0;

constexpr uint8_t ColorPhases = 5;
constexpr uint8_t FramePhase = 5;
constexpr uint8_t CornersPhase = 6;
constexpr uint8_t GridPhase = 7;
constexpr uint8_t GradientPhase = 8;
constexpr uint8_t TextPhase = 9;
constexpr uint8_t AnimationPhase = 10;
constexpr uint8_t BrightnessFirstPhase = 11;
constexpr uint8_t PhaseCount = 15;

const uint16_t fillColors[ColorPhases] = {Red, Green, Blue, White, Black};
const char *const phaseNames[PhaseCount] = {
    "RED", "GREEN", "BLUE", "WHITE", "BLACK", "FRAME", "CORNERS",
    "GRID", "GRADIENT", "TEXT", "ANIMATION", "BL 25%", "BL 50%",
    "BL 75%", "BL 100%"};

uint8_t phase = 0;
uint32_t phaseStartedAt = 0;
uint32_t lastFrameAt = 0;
int16_t rectangleX = 0;
int8_t rectangleDirection = 1;
bool displayReady = false;

void setBrightness(uint8_t percent) {
  const uint8_t duty = (static_cast<uint16_t>(percent) * 255) / 100;
  analogWrite(hardware::Backlight,
              hardware::BacklightActiveLow ? 255 - duty : duty);
}

void drawPhase() {
  Serial.print("LCD test: ");
  Serial.println(phaseNames[phase]);

  if (phase < ColorPhases) {
    display.fillScreen(fillColors[phase]);
  } else if (phase == FramePhase) {
    display.fillScreen(Black);
    display.drawRect(0, 0, display.width(), display.height(), White);
  } else if (phase == CornersPhase) {
    display.fillScreen(Black);
    display.fillRect(0, 0, 8, 8, Red);
    display.fillRect(display.width() - 8, 0, 8, 8, Green);
    display.fillRect(0, display.height() - 8, 8, 8, Blue);
    display.fillRect(display.width() - 8, display.height() - 8, 8, 8, Yellow);
  } else if (phase == GridPhase) {
    display.fillScreen(Black);
    for (int16_t x = 0; x < display.width(); x += 20) {
      display.drawFastVLine(x, 0, display.height(), White);
    }
    for (int16_t y = 0; y < display.height(); y += 10) {
      display.drawFastHLine(0, y, display.width(), White);
    }
  } else if (phase == GradientPhase) {
    for (int16_t x = 0; x < display.width(); ++x) {
      const uint8_t red = (x * 255) / (display.width() - 1);
      const uint8_t blue = 255 - red;
      display.drawFastVLine(x, 0, display.height(),
                            display.color565(red, 128, blue));
    }
  } else if (phase == TextPhase) {
    display.fillScreen(Black);
    display.setTextColor(White);
    display.setTextSize(1);
    display.setCursor(4, 2);
    display.print("ST7789P3 284x76");
    display.setTextSize(2);
    display.setCursor(4, 18);
    display.print("Pico W SPI0");
    display.setTextSize(3);
    display.setCursor(4, 44);
    display.print("LCD TEST");
  } else if (phase == AnimationPhase) {
    display.fillScreen(Black);
    rectangleX = 0;
    rectangleDirection = 1;
    lastFrameAt = millis();
    display.fillRect(rectangleX, 28, 24, 20, Yellow);
  } else {
    const uint8_t percent = (phase - BrightnessFirstPhase + 1) * 25;
    display.fillScreen(White);
    display.fillRect(0, 0, display.width() / 3, display.height(), Red);
    display.fillRect(display.width() / 3, 0, display.width() / 3,
                     display.height(), Green);
    display.fillRect(2 * (display.width() / 3), 0,
                     display.width() - 2 * (display.width() / 3),
                     display.height(), Blue);
    setBrightness(percent);
    Serial.print("Backlight: ");
    Serial.print(percent);
    Serial.println('%');
  }
  phaseStartedAt = millis();
}

void setup() {
  Serial.begin(115200);
  pinMode(hardware::Backlight, OUTPUT);
  analogWriteFreq(hardware::BacklightPwmFrequency);
  analogWriteRange(255);
  setBrightness(0);

  Serial.println("Pico W LCD test starting");
  if (!display.begin(hardware::SpiFrequency)) {
    Serial.println("LCD SPI initialization failed");
    return;
  }
  if (display.width() != 284 || display.height() != 76) {
    Serial.println("Unexpected LCD dimensions");
    return;
  }
  Serial.println("SPI0 10 MHz, 284x76, native offset 82/18");
  setBrightness(100);
  displayReady = true;
  drawPhase();
}

void loop() {
  if (!displayReady) {
    return;
  }

  const uint32_t now = millis();
  if (phase == AnimationPhase && now - lastFrameAt >= 30) {
    display.fillRect(rectangleX, 28, 24, 20, Black);
    if (rectangleX <= 0) {
      rectangleDirection = 1;
    } else if (rectangleX >= display.width() - 24) {
      rectangleDirection = -1;
    }
    rectangleX += rectangleDirection * 4;
    display.fillRect(rectangleX, 28, 24, 20, Yellow);
    lastFrameAt = now;
  }

  const uint32_t duration = phase == AnimationPhase ? 2400 : 1000;
  if (now - phaseStartedAt >= duration) {
    phase = (phase + 1) % PhaseCount;
    if (phase == 0) {
      setBrightness(100);
      Serial.println("LCD test cycle complete");
    }
    drawPhase();
  }
}
