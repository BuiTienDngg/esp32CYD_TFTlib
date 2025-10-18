#include <Arduino.h>
#include <SPI.h>
#include <TFT_Touch.h>
#include <TFT_eSPI.h>

TFT_eSPI tft = TFT_eSPI();
TFT_Touch touch = TFT_Touch(XPT2046_CS, XPT2046_CLK, XPT2046_MOSI, XPT2046_MISO);

#define TFT_HOR_RES   320
#define TFT_VER_RES   240

uint16_t HMIN = 321, HMAX = 3679, VMIN = 485, VMAX = 3650;
#define XYSWAP 1
enum ScreenMode { HOME, DRAW, SETTINGS, ABOUT };
ScreenMode currentScreen = HOME;
//--- Giao diện ---
int toolbarHeight = 40;
int currentColor = TFT_WHITE;
int brushSize = 3;
uint16_t bgColor = TFT_BLACK;
int selectedColorIndex = 6; // Màu trắng mặc định (index = 6)
int indexPressedEraser = 0;
long long lastTime = 0;
//--- Bảng màu ---
uint16_t colors[8] = {
  TFT_RED, TFT_GREEN, TFT_BLUE, TFT_YELLOW,
  TFT_CYAN, TFT_MAGENTA, TFT_WHITE, TFT_BLACK
};
void drawBackButton() {
  int x = 5, y = 210, size = 25;
  tft.fillRoundRect(x, y, size, size, 4, TFT_RED);
  tft.drawRoundRect(x, y, size, size, 4, TFT_WHITE);

  // Mũi tên "<"
  tft.drawLine(x + 16, y + 6, x + 9, y + 12, TFT_WHITE);
  tft.drawLine(x + 9, y + 12, x + 16, y + 18, TFT_WHITE);
}
//--- Vẽ thanh công cụ ---
void drawToolbar() {
  tft.fillRect(0, 0, TFT_HOR_RES, toolbarHeight, TFT_DARKGREY);
  tft.drawRect(0, 0, TFT_HOR_RES, toolbarHeight, TFT_WHITE);

  // Ô Brush
  tft.fillRect(5, 5, 90, brushSize * 2, TFT_NAVY);
  tft.setTextColor(TFT_WHITE, TFT_DARKGREY);
  tft.drawCentreString("Brush", 50, 23, 2);
  tft.setTextColor(TFT_YELLOW, TFT_DARKGREY);
  tft.drawCentreString(String(brushSize), 75, 23, 2);

  // // Hiển thị hình tròn mô phỏng nét vẽ
  // tft.fillCircle(25, 20, brushSize, TFT_BLUE);
  // tft.drawRect(5, 5, 90, 30, TFT_WHITE);  // viền ô Brush

  // Ô chọn màu (rộng hơn)
  int boxW = 25;
  for (int i = 0; i < 8; i++) {
    int x = 110 + i * boxW;
    tft.fillRect(x, 5, boxW, 30, colors[i]);

    // Viền sáng quanh màu đang chọn
    if (i == selectedColorIndex) {
      tft.drawRect(x - 1, 4, boxW + 2, 32, TFT_WHITE);
      tft.drawRect(x - 2, 3, boxW + 4, 34, TFT_YELLOW);
    } else {
      tft.drawRect(x, 5, boxW, 30, TFT_BLACK);
    }
  }
  // Vẽ nút Back nhỏ ở góc phải dưới
  drawBackButton();
}
void drawHomeScreen() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawCentreString("MAIN MENU", 160, 20, 4);

  // Nút 1: Drawing Board
  tft.fillRoundRect(60, 70, 200, 40, 8, TFT_DARKCYAN);
  tft.drawRoundRect(60, 70, 200, 40, 8, TFT_WHITE);
  tft.drawCentreString("Drawing Board", 160, 80, 2);

  // Nút 2: Settings
  tft.fillRoundRect(60, 120, 200, 40, 8, TFT_DARKGREEN);
  tft.drawRoundRect(60, 120, 200, 40, 8, TFT_WHITE);
  tft.drawCentreString("Settings", 160, 130, 2);

  // Nút 3: About
  tft.fillRoundRect(60, 170, 200, 40, 8, TFT_NAVY);
  tft.drawRoundRect(60, 170, 200, 40, 8, TFT_WHITE);
  tft.drawCentreString("About", 160, 180, 2);
}
void setup() {
  Serial.begin(115200);
  tft.init();
  touch.setCal(524, 3478, 761, 3406, 320, 240, 1);
  tft.setRotation(1);
  touch.setRotation(1);

  tft.fillScreen(bgColor);
  drawHomeScreen();
}

void loop() {
  if (touch.Pressed()) {
    int x = touch.X();
    int y = touch.Y();
    Serial.printf("x: %d, y: %d \r\n", x, y);
    // ========== MÀN HÌNH CHÍNH ==========
    if (currentScreen == HOME) {
      if (x > 60 && x < 260 && y > 70 && y < 110) {
        currentScreen = DRAW;
        tft.fillScreen(bgColor);
        drawToolbar();
        delay(300);
      } else if (x > 60 && x < 260 && y > 120 && y < 160) {
        currentScreen = SETTINGS;
        tft.fillScreen(TFT_BLACK);
        tft.setTextColor(TFT_WHITE);
        tft.drawCentreString("Settings screen (coming soon)", 160, 120, 2);
        delay(500);
        drawHomeScreen();
        currentScreen = HOME;
      } else if (x > 60 && x < 260 && y > 170 && y < 210) {
        currentScreen = ABOUT;
        tft.fillScreen(TFT_BLACK);
        tft.setTextColor(TFT_CYAN);
        tft.drawCentreString("ESP32 CYD Paint Board", 160, 100, 2);
        tft.setTextColor(TFT_YELLOW);
        tft.drawCentreString("Touch to return", 160, 160, 2);
        delay(500);
        drawHomeScreen();
        currentScreen = HOME;
      }
    }
    // ========== MÀN HÌNH VẼ ==========
    else if (currentScreen == DRAW) {
      // Nếu bấm trên thanh công cụ
        if (x < 20 && y > 210) {
          currentScreen = HOME;
          drawHomeScreen();
          delay(300);
        }else if (y < toolbarHeight) {
        // Ô Brush
        if (x >= 5 && x < 95) {
          brushSize += 1;
          if (brushSize > 10) brushSize = 1;
          drawToolbar();
          delay(150);
        }
        // Ô chọn màu
        else if (x >= 110 && x < 110 + 8 * 25) {
          int index = (x - 110) / 25;
          currentColor = colors[index];
          selectedColorIndex = index;
          drawToolbar();
          delay(250);
          Serial.printf("ô được nhấn: %d \r\n", currentColor);
          if(currentColor == 0){
            indexPressedEraser++;
          }
          if(indexPressedEraser > 1){
              tft.fillScreen(bgColor);
              drawToolbar();
              Serial.println("🧹 Cleared screen!");
              indexPressedEraser = 0;
          }
          
        }
      }
      // Nếu bấm trong vùng vẽ
      else {
        tft.fillCircle(x, y, brushSize, currentColor);
      }
    }
  }
}
