#pragma once
#include <stdint.h>
#include <string.h>

#include <string>
#include <vector>

#define U8G2_R3 3
#define U8G2_R1 1
inline int fakeU8g2Driver = 0;
inline int fakeU8g2Contrast = -1;
inline int fakeU8g2PowerSave = 0;
inline int fakeU8g2Transfers = 0;
extern int fakeU8g2BoundsErrors;
extern int fakeU8g2DrawCalls;
inline const uint8_t u8g2_font_6x10_tf[] = {0};
inline const uint8_t u8g2_font_10x20_tf[] = {0};
inline std::vector<std::string> fakeU8g2Text;
struct FakeU8g2TextDraw {
    int x, y;
    std::string text;
};
inline std::vector<FakeU8g2TextDraw> fakeU8g2TextDraws;
struct FakeU8g2Xbm {
    int x, y;
    unsigned width, height;
};
inline std::vector<FakeU8g2Xbm> fakeU8g2Xbms;

struct FakeU8g2 {
    const uint8_t* font_ = nullptr;
    uint8_t buffer_[1024] = {};
    size_t bufferPos_ = 0;
    void record(const void* data, size_t size) {
        if (bufferPos_ + size <= sizeof(buffer_)) {
            memcpy(buffer_ + bufferPos_, data, size);
            bufferPos_ += size;
        }
    }
    void begin() {
    }
    void setContrast(uint8_t contrast) {
        fakeU8g2Contrast = contrast;
    }
    void setPowerSave(uint8_t value) {
        fakeU8g2PowerSave = value;
    }
    void clearBuffer() {
        memset(buffer_, 0, sizeof(buffer_));
        bufferPos_ = 0;
    }
    void sendBuffer() {
        ++fakeU8g2Transfers;
    }
    uint8_t* getBufferPtr() { return buffer_; }
    void setFont(const uint8_t* font) {
        font_ = font;
    }
    void drawStr(int x, int y, const char* text) {
        record(&x, sizeof(x));
        record(&y, sizeof(y));
        record(text, strlen(text) + 1);
        fakeU8g2Text.emplace_back(text);
        fakeU8g2TextDraws.push_back({x, y, text});
        ++fakeU8g2DrawCalls;
        const int fontWidth = font_ == u8g2_font_10x20_tf ? 10 : 6;
        if (x < 0 || y < 0 || y > 128 || x + (int)strlen(text) * fontWidth > 64)
            ++fakeU8g2BoundsErrors;
    }
    void drawHLine(int x, int y, int width) {
        record(&x, sizeof(x));
        record(&y, sizeof(y));
        record(&width, sizeof(width));
        ++fakeU8g2DrawCalls;
        if (x < 0 || y < 0 || y >= 128 || x + width > 64)
            ++fakeU8g2BoundsErrors;
    }
    void drawFrame(int x, int y, int width, int height) {
        record(&x, sizeof(x));
        record(&y, sizeof(y));
        record(&width, sizeof(width));
        record(&height, sizeof(height));
        ++fakeU8g2DrawCalls;
        if (x < 0 || y < 0 || x + width > 64 || y + height > 128)
            ++fakeU8g2BoundsErrors;
    }
    void drawXBM(int x, int y, int width, int height, const uint8_t*) {
        record(&x, sizeof(x));
        record(&y, sizeof(y));
        record(&width, sizeof(width));
        record(&height, sizeof(height));
        fakeU8g2Xbms.push_back({x, y, (unsigned)width, (unsigned)height});
        ++fakeU8g2DrawCalls;
        if (x < 0 || y < 0 || x + width > 64 || y + height > 128)
            ++fakeU8g2BoundsErrors;
    }
};

struct U8G2_ST7565_ERC12864_F_4W_HW_SPI : FakeU8g2 {
    U8G2_ST7565_ERC12864_F_4W_HW_SPI(uint8_t, int, int, int) {
        fakeU8g2Driver = 1;
    }
};

struct U8G2_ST7565_ERC12864_ALT_F_4W_HW_SPI : FakeU8g2 {
    U8G2_ST7565_ERC12864_ALT_F_4W_HW_SPI(uint8_t, int, int, int) {
        fakeU8g2Driver = 2;
    }
};
