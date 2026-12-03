#pragma once
#include <stddef.h>
#include <stdint.h>

namespace AudioOutput {
enum class AudioEvent : uint8_t {
    FlightStarted,
    FlightEnded,
    GpsAcquired,
    GpsLost,
    AltitudeLimitApproaching,
};
struct Status {
    bool taskRunning = false, ready = false;
    int lastError = 0;
    uint32_t failures = 0;
};
Status status();
// Called once from setup. Allocates a dedicated Core-1 audio task.
bool begin();
bool publishEvent(AudioEvent event);
// Nonblocking mailbox; refresh every sensor tick, including steady tones.
void setTone(uint32_t frequency, int volume);
void setVarioTone(uint32_t frequency, int volume, uint32_t periodMs, uint32_t onDurationMs,
                  bool isSinkAlarm);
// Flash-resident mono PCM, played once with priority over the tone mailbox.
void playClip(const int16_t* samples, size_t sampleCount, int volume);
void stopClip();
} // namespace AudioOutput
