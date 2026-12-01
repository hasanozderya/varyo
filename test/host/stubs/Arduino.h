#pragma once
#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include <algorithm>
#include <assert.h>
#include <string>
class String : public std::string {
public:
    using std::string::string;
    using std::string::operator=;
    String(const std::string& value) : std::string(value) {}
};
struct EspHost {
    uint32_t getFreeHeap() const { return 200000; }
    uint32_t getMinFreeHeap() const { return 150000; }
};
inline EspHost ESP;
#define OUTPUT 1
#define HIGH 1
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
using std::min;
using std::max;
#define PI 3.14159265358979323846
#define DEG_TO_RAD (PI/180.0)
#define RAD_TO_DEG (180.0/PI)
#define constrain(x,a,b) ((x)<(a)?(a):((x)>(b)?(b):(x)))
using portMUX_TYPE = int;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(x) ((void)(x))
#define portEXIT_CRITICAL(x) ((void)(x))
#define configASSERT(x) assert(x)
#define PROGMEM
extern uint64_t fakeUs;
extern uint32_t fakeToneHz, fakeDuty, toneChanges;
inline uint32_t micros() { return (uint32_t)fakeUs; }
inline uint32_t millis() { return (uint32_t)(fakeUs/1000); }
inline bool ledcAttach(int, uint32_t, int) { return true; }
inline uint32_t ledcChangeFrequency(int, uint32_t hz, int) { ++toneChanges; fakeToneHz = hz; return hz; }
inline bool ledcWrite(int, uint32_t duty) { fakeDuty = duty; return true; }
