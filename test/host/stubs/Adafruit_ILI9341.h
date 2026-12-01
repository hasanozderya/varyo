#pragma once
#include <stdint.h>

#include <string>
#include <vector>
#define ILI9341_BLACK 0
#define ILI9341_WHITE 65535
extern std::vector<std::string> fakeDisplayText;
extern unsigned fakeDisplayBoundsErrors;
struct FakeDisplayLine {
    int x1, y1, x2, y2;
};
inline std::vector<FakeDisplayLine> fakeDisplayLines;
struct FakeDisplayRect {
    int x, y, width, height;
};
inline std::vector<FakeDisplayRect> fakeDisplayRects;
class Adafruit_ILI9341 {
    int x_ = 0, y_ = 0, size_ = 1;
    void bounds(int x, int y, int w, int h) {
        if (x < 0 || y < 0 || x + w > 320 || y + h > 240)
            ++fakeDisplayBoundsErrors;
    }

  public:
    Adafruit_ILI9341(int, int, int) {
    }
    void begin(int) {
    }
    void setRotation(int) {
    }
    void fillScreen(int) {
    }
    void setTextColor(int, int = 0) {
    }
    void setTextSize(int size) {
        size_ = size;
    }
    void setCursor(int x, int y) {
        x_ = x;
        y_ = y;
    }
    void fillRoundRect(int x, int y, int w, int h, int, int) {
        bounds(x, y, w, h);
    }
    void drawRoundRect(int x, int y, int w, int h, int, int) {
        bounds(x, y, w, h);
    }
    void fillRect(int x, int y, int w, int h, int) {
        fakeDisplayRects.push_back({x, y, w, h});
        bounds(x, y, w, h);
    }
    void fillCircle(int x, int y, int r, int) {
        bounds(x - r, y - r, r * 2 + 1, r * 2 + 1);
    }
    void drawLine(int x, int y, int xx, int yy, int) {
        fakeDisplayLines.push_back({x, y, xx, yy});
        bounds(x, y, 1, 1);
        bounds(xx, yy, 1, 1);
    }
    void print(const char* text) {
        fakeDisplayText.emplace_back(text);
        bounds(x_, y_, (int)std::string(text).size() * 6 * size_, 8 * size_);
    }
};
