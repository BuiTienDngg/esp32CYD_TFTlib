#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <SD.h>
#include <SPI.h>
#include <TJpg_Decoder.h>
#include <TFT_eSPI.h>
#include <TFT_Touch.h>

//======================== WiFi ==========================
#define WIFI_SSID "Chuong"
#define WIFI_PASS "1234554321"

//======================== Màn hình & Cảm ứng ==========================
TFT_eSPI tft = TFT_eSPI();
TFT_Touch touch = TFT_Touch(XPT2046_CS, XPT2046_CLK, XPT2046_MOSI, XPT2046_MISO);
#define TFT_HOR_RES 320
#define TFT_VER_RES 240
#define SD_CS 5

//======================== Trạng thái ==========================
enum ScreenMode { HOME, DRAW, SETTINGS, ABOUT, SHOWIMG };
ScreenMode currentScreen = HOME;

//======================== Biến chung ==========================
uint16_t bgColor = TFT_BLACK;
int toolbarHeight = 40;
int currentColor = TFT_WHITE;
int brushSize = 3;
int selectedColorIndex = 6;
int indexPressedEraser = 0;
bool colorSelected = true;
#define SWIPE_HISTORY 5
int swipeX[SWIPE_HISTORY];
int swipeY[SWIPE_HISTORY];
int swipeIndex = 0;
bool swipeFull = false;

uint16_t colors[9] = {
  TFT_RED, TFT_GREEN, TFT_BLUE, TFT_YELLOW,
  TFT_CYAN, TFT_MAGENTA, TFT_WHITE, TFT_BLACK, TFT_DARKGREY
};

//======================== Biến cho Show Image ==========================
WebServer server(80);
String imageFiles[50];
int imageCount = 0;
int currentImageIndex = 0;
int zoomLevel = 1, autoScale = 1;
int xOffset = 0, yOffset = 0, lastX = 0, lastY = 0;
bool isPanning = false;

//======================== CALLBACK GIẢI MÃ ẢNH ==========================
bool tft_output(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t* bitmap) {
  if (y >= (tft.height() - toolbarHeight)) return 0;
  tft.pushImage(x, y + toolbarHeight, w, h, bitmap);
  return 1;
}

//======================== HÀM VẼ GIAO DIỆN ==========================
void drawBackButton() {
  int x = 5, y = 210, size = 25;
  tft.fillRoundRect(x, y, size, size, 4, TFT_RED);
  tft.drawRoundRect(x, y, size, size, 4, TFT_WHITE);
  tft.drawLine(x + 16, y + 6, x + 9, y + 12, TFT_WHITE);
  tft.drawLine(x + 9, y + 12, x + 16, y + 18, TFT_WHITE);
}

void drawToolbar() {
  tft.fillRect(0, 0, 320, toolbarHeight, TFT_DARKGREY);
  tft.drawRect(0, 0, 320, toolbarHeight, TFT_WHITE);

  // Brush
  tft.fillRect(5, 5, 90, brushSize * 2, TFT_NAVY);
  // tft.setTextColor(TFT_WHITE, TFT_NAVY);
  // tft.drawCentreString("Brush", 50, 8, 2);
  // tft.fillCircle(25, 20, brushSize, TFT_BLUE);
  // tft.setTextColor(TFT_YELLOW, TFT_NAVY);
  // tft.drawCentreString(String(brushSize), 75, 12, 2);

  // Màu
  int boxW = 23;
  for (int i = 0; i < 9; i++) {
    int x = 110 + i * boxW;
    tft.fillRect(x, 5, boxW, 30, colors[i]);
    // Nếu đang chọn màu này & colorSelected == true → hiển thị viền vàng
    if (colorSelected && i == selectedColorIndex) {
      tft.drawRect(x - 1, 4, boxW + 2, 32, TFT_WHITE);
      tft.drawRect(x - 2, 3, boxW + 4, 34, TFT_YELLOW);
    } else {
      tft.drawRect(x, 5, boxW, 30, TFT_BLACK);
    }
  }
  drawBackButton();
  if(currentScreen  == SHOWIMG){
    tft.fillRoundRect(100, 220, 25, 25, 4, TFT_BLACK);
    tft.drawCentreString("+", 115, 220, 4);
    // Zoom -
    tft.fillRoundRect(180, 220, 25, 25, 4, TFT_BLACK);
    tft.drawCentreString("-", 195, 220, 4);
  }
}


//======================== MÀN HÌNH HOME ==========================
void drawHomeScreen() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawCentreString("MAIN MENU", 160, 20, 4);

  // 1. Drawing Board
  tft.fillRoundRect(60, 60, 200, 40, 8, TFT_DARKCYAN);
  tft.drawRoundRect(60, 60, 200, 40, 8, TFT_WHITE);
  tft.drawCentreString("Drawing Board", 160, 70, 2);

  // 2. Show Image
  tft.fillRoundRect(60, 110, 200, 40, 8, TFT_MAROON);
  tft.drawRoundRect(60, 110, 200, 40, 8, TFT_WHITE);
  tft.drawCentreString("Show Image", 160, 120, 2);

  // 3. Settings
  tft.fillRoundRect(60, 160, 200, 40, 8, TFT_DARKGREEN);
  tft.drawRoundRect(60, 160, 200, 40, 8, TFT_WHITE);
  tft.drawCentreString("Settings", 160, 170, 2);

  // 4. About
  tft.fillRoundRect(60, 210, 200, 30, 8, TFT_NAVY);
  tft.drawRoundRect(60, 210, 200, 30, 8, TFT_WHITE);
  tft.drawCentreString("About", 160, 217, 2);
}

//======================== CHỨC NĂNG SHOW IMAGE ==========================
void scanImages() {
  imageCount = 0;
  File root = SD.open("/");
  while (true) {
    File file = root.openNextFile();
    if (!file) break;
    String name = file.name();
    if (name.startsWith("/")) name = name.substring(1);
    name.toLowerCase();
    if (name.endsWith(".jpg") || name.endsWith(".jpeg")) {
      if (imageCount < 30) imageFiles[imageCount++] = name;
    }
    file.close();
  }
}

void drawImage() {
  if (imageCount == 0) return;
  String path = "/" + imageFiles[currentImageIndex];
  if (!SD.exists(path)) return;

  // Giới hạn hiển thị từ y = toolbarHeight đến y = 210
  int displayHeight = 240 - toolbarHeight;
  tft.fillRect(0, toolbarHeight, 320, displayHeight, TFT_BLACK);

  TJpgDec.setJpgScale(zoomLevel);
  TJpgDec.drawSdJpg(xOffset, 0, path.c_str());
  drawToolbar();
}


void showCurrentImage(bool resetScale = false) {
  if (imageCount == 0) return;
  String path = "/" + imageFiles[currentImageIndex];
  if (!SD.exists(path)) return;
  File imgFile = SD.open(path);
  size_t size = imgFile.size();
  imgFile.close();
  if (size < 20000) {
    autoScale = 1;
  }
  else{
    if (size < 80000) autoScale = 2;
    else if (size < 160000) autoScale = 4;
    else autoScale = 8;
    yOffset = 0;
  }
  
  if (resetScale) { 
    zoomLevel = autoScale; 
    yOffset = -40; 
    // yOffset = yOffset - 40;
  }
  tft.fillRect(0, toolbarHeight, 320, 200, TFT_BLACK);
  TJpgDec.setJpgScale(zoomLevel);
  TJpgDec.drawSdJpg(xOffset, 0 , path.c_str());
  drawToolbar();
}

//======================== WEB UPLOAD ==========================
File uploadFile;
void handleRoot() {
  String html =
    "<h2>Upload Image</h2>"
    "<form method='POST' action='/upload' enctype='multipart/form-data'>"
    "<input type='file' name='file'><input type='submit' value='Upload'></form>";
  server.send(200, "text/html", html);
}
void handleUpload() {
  HTTPUpload &upload = server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    String filename = "/" + upload.filename;
    if (!filename.endsWith(".jpg")) filename += ".jpg";
    uploadFile = SD.open(filename, FILE_WRITE);
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (uploadFile) uploadFile.write(upload.buf, upload.currentSize);
  } else if (upload.status == UPLOAD_FILE_END) {
    if (uploadFile) uploadFile.close();
    delay(200);
    scanImages();
    showCurrentImage();
    server.send(200, "text/plain", "✅ Upload complete!");
  }
}

//======================== SETUP ==========================
void setup() {
  Serial.begin(115200);
  tft.init(); tft.setRotation(1);
  touch.setCal(524, 3478, 761, 3406, 320, 240, 1);
  touch.setRotation(1);
  tft.fillScreen(bgColor);

  if (!SD.begin(SD_CS)) {
    tft.drawCentreString("⚠️ SD init failed!", 160, 120, 2);
    while (1);
  }

  TJpgDec.setSwapBytes(true);
  TJpgDec.setCallback(tft_output);

  WiFi.begin(WIFI_SSID, WIFI_PASS);
  tft.drawCentreString("Connecting Wi-Fi...", 160, 100, 2);
  while (WiFi.status() != WL_CONNECTED) delay(200);
  tft.fillScreen(TFT_BLACK);
  tft.drawCentreString(WiFi.localIP().toString(), 160, 120, 2);
  delay(1000);

  server.on("/", HTTP_GET, handleRoot);
  server.on("/upload", HTTP_POST, []() {}, handleUpload);
  server.begin();

  scanImages();
  drawHomeScreen();
}

//======================== LOOP ==========================
void loop() {
  server.handleClient();

  if (touch.Pressed()) {
    int x = touch.X(), y = touch.Y();
    // Serial.printf("x = %d, y = %d \r\n",x,y);
    // ---------- HOME ----------
    if (currentScreen == HOME) {
      if (x > 60 && x < 260 && y > 60 && y < 100) { // Drawing Board
        currentScreen = DRAW;
        tft.fillScreen(bgColor);
        drawToolbar();
        delay(300);
      }
      else if (x > 60 && x < 260 && y > 110 && y < 150) { // Show Image
        currentScreen = SHOWIMG;
        showCurrentImage();
        delay(300);
      }
      else if (x > 60 && x < 260 && y > 160 && y < 200) { // Settings
        currentScreen = SETTINGS;
        tft.fillScreen(TFT_BLACK);
        tft.setTextColor(TFT_WHITE);
        tft.drawCentreString("Settings screen (coming soon)", 160, 120, 2);
        delay(700);
        drawHomeScreen(); currentScreen = HOME;
      }
      else if (x > 60 && x < 260 && y > 210 && y < 240) { // About
        currentScreen = ABOUT;
        tft.fillScreen(TFT_BLACK);
        tft.setTextColor(TFT_CYAN);
        tft.drawCentreString("ESP32 CYD Paint Viewer", 160, 100, 2);
        tft.setTextColor(TFT_YELLOW);
        tft.drawCentreString("Touch to return", 160, 160, 2);
        delay(700);
        drawHomeScreen(); currentScreen = HOME;
      }
    }

    // ---------- DRAW ----------
    else if (currentScreen == DRAW) {
      if (x < 35 && y > 210) {
        currentScreen = HOME; drawHomeScreen(); delay(300);
      }
      else if (y < toolbarHeight) {
        if (x >= 5 && x < 95) { brushSize++; if (brushSize > 10) brushSize = 1; drawToolbar(); delay(150); }
        else if (x >= 110 && x < 110 + 9 * 23) {
          int index = (x - 110) / 23;
          currentColor = colors[index]; selectedColorIndex = index; drawToolbar(); delay(200);
          if (currentColor == 0) indexPressedEraser++;
          if (indexPressedEraser > 1) { tft.fillScreen(bgColor); drawToolbar(); indexPressedEraser = 0; }
        }
      } else { tft.fillCircle(x, y, brushSize, currentColor); }
    }

    // ---------- SHOW IMAGE ----------
    else if (currentScreen == SHOWIMG) {
      static bool touching = false;

      if (touch.Pressed()) {
        int x = touch.X(), y = touch.Y();

        // Ghi nhận vị trí chạm gần nhất vào buffer
        swipeX[swipeIndex] = x;
        swipeY[swipeIndex] = y;
        swipeIndex = (swipeIndex + 1) % SWIPE_HISTORY;
        if (swipeIndex == 0) swipeFull = true;

        if (!touching) {
          touching = true;
        }

        // Nút Back
        if (x < 35 && y > 210) {
          currentScreen = HOME;
          drawHomeScreen();
          delay(300);
        }
        // Zoom +
        else if (x > 100 && x < 140 && y > 210) {
          if (zoomLevel > 1) zoomLevel /= 2;
          drawImage();
          delay(200);
        }
        // Zoom -
        else if (x > 180 && x < 220 && y > 210) {
          if (zoomLevel < 8) zoomLevel *= 2;
          drawImage();
          delay(200);
        }
        // Brush
        else if (y < toolbarHeight && x >= 5 && x < 95) {
          brushSize++;
          if (brushSize > 10) brushSize = 1;
          drawToolbar();
          delay(150);
        }
        // Chọn / bỏ chọn màu
        else if (y < toolbarHeight && x >= 110 && x < 110 + 9 * 23) {
          int index = (x - 110) / 23;
          if (selectedColorIndex == index && colorSelected) {
            colorSelected = false;
          } else {
            selectedColorIndex = index;
            currentColor = colors[index];
            colorSelected = true;
          }
          drawToolbar();
          delay(150);
        }
        // Vẽ hoặc Pan
        else if (y >= toolbarHeight && y < 210) {
          if (colorSelected) {
            // Đang chọn màu => vẽ
            tft.fillCircle(x, y, brushSize, currentColor);
          } else if (zoomLevel > autoScale) {
            // Không chọn màu => pan ảnh
            if (!isPanning) {
              isPanning = true;
              lastX = x; lastY = y;
            } else {
              xOffset += (x - lastX);
              yOffset += (y - lastY);
              lastX = x; lastY = y;
              drawImage();
            }
          }
        }
      } 
      else if (touching) {
        touching = false;
        isPanning = false;

        if (!colorSelected && swipeFull) {
          // Tính xu hướng X
          bool increasing = true;
          bool decreasing = true;

          for (int i = 1; i < SWIPE_HISTORY; i++) {
            int prev = swipeX[(swipeIndex + i - 1) % SWIPE_HISTORY];
            int curr = swipeX[(swipeIndex + i) % SWIPE_HISTORY];

            if (curr <= prev) increasing = false;
            if (curr >= prev) decreasing = false;
          }

          // Xác định lướt
          if (increasing) {
            currentImageIndex = (currentImageIndex - 1 + imageCount) % imageCount;
            showCurrentImage();
            Serial.println("⏪ Swipe Right → Prev Image");
          } 
          else if (decreasing) {
            currentImageIndex = (currentImageIndex + 1) % imageCount;
            showCurrentImage();
            Serial.println("⏩ Swipe Left → Next Image");
          }
        }

        // Reset swipe buffer
        swipeFull = false;
        swipeIndex = 0;
      }
    }


  } else isPanning = false;
}
