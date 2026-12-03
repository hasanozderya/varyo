#include "audio_pcm.h"
#include "audio_output.h"
#include "buzzer.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

uint64_t fakeUs = 0;
uint32_t fakeToneHz = 0, fakeDuty = 0, toneChanges = 0;
static AudioToneRequest toneRequest;

void AudioOutput::setTone(uint32_t frequency, int volume) {
    setVarioTone(frequency, volume, 0, 0, false);
}
void AudioOutput::setVarioTone(uint32_t frequency, int volume, uint32_t periodMs,
                               uint32_t onMs, bool sink) {
    toneRequest = {frequency, volume, (uint32_t)(fakeUs / 1000), periodMs, onMs, sink};
}
void AudioOutput::stopClip() {}
void AudioOutput::playClip(const int16_t*, size_t, int) {}

static void check(bool condition, const char* message) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

int main() {
    AudioPcm pcm;
    int16_t monoSamples[1600]{};
    pcm.render(monoSamples, 1600, 1000, 100);
    pcm.render(monoSamples, 1600, 1000, 100);
    int16_t samples[1600]{};
    pcm.render(samples, 1600, 1000, 100);
    pcm.render(samples, 1600, 1000, 100);
    double fundamental = 0, second = 0;
    for (int i = 0; i < 1600; ++i) {
        fundamental += samples[i] * std::sin(6.28318530718 * i / 16);
        second += samples[i] * std::sin(6.28318530718 * i / 8);
    }
    check(fundamental > 11500000 && fundamental < 11600000, "master gain limits fundamental");
    check(std::fabs(second / fundamental - 0.18) < 0.002, "second harmonic is 18 percent");

    AudioPcm halfVolume;
    halfVolume.render(samples, 320, 1000, 50);
    check(samples[100] > 3500 && samples[100] < 4000,
          "half-volume attack still takes 12 ms");

    pcm.render(samples, 1600, 0, 100);
    check(samples[100] != 0, "release is longer than 5 ms");
    for (int i = 192; i < 1600; ++i)
        check(samples[i] == 0, "release ends after 12 ms");

    AudioToneRequest beep{1000, 100, 100, 120, 54, false};
    AudioPcm gated;
    int16_t beeps[1920]{};
    gated.render(beeps, 1920, beep, 100);
    check(beeps[300] != 0, "beep opens at the start of the period");
    check(beeps[1150] == 0, "beep remains silent after its release");
    check(beeps[1918] == 0, "beep stays silent until the next period");
    gated.render(beeps, 320, beep, 100);
    check(beeps[100] != 0, "beep restarts at the next period");
    gated.render(beeps, 320, beep, 300);
    for (int i = 192; i < 320; ++i)
        check(beeps[i] == 0, "stale command fades to silence");
    gated.render(beeps, 320, beep, 100);
    check(beeps[100] != 0, "fresh beep restarts after a stale command");

    AudioPcm whole, split;
    int16_t a[1920]{}, b[1920]{};
    whole.render(a, 1920, beep, 100);
    split.render(b, 731, beep, 100);
    split.render(b + 731, 1189, beep, 100);
    for (int i = 0; i < 1920; ++i)
        check(a[i] == b[i], "beep timing and phase are continuous across DMA blocks");

    AudioToneRequest sink{1000, 100, 100, 120, 54, true};
    AudioPcm sinkPcm;
    sinkPcm.render(beeps, 1920, sink, 100);
    double sinkFundamental = 0, third = 0;
    for (int i = 320; i < 1920; ++i) {
        sinkFundamental += beeps[i] * std::sin(6.28318530718 * i / 16);
        third += beeps[i] * std::sin(6.28318530718 * i * 3 / 16);
    }
    check(std::fabs(third / sinkFundamental - 0.15) < 0.002,
          "sink alarm is continuous and includes 15 percent third harmonic");

    AudioParams settings{};
    settings.climbDeadbandMps = 0.14f;
    settings.climbMaxMps = 5.0f;
    settings.sinkAlarmEnabled = true;
    settings.sinkAlarmMps = -2.2f;
    settings.toneMinHz = 480;
    settings.toneMaxHz = 1650;
    settings.sinkToneHz = 450;
    settings.enabled = true;
    settings.volume = 100;
    settings.strongSinkMps = -5.0f;
    settings.periodMinMs = 130;
    settings.periodMaxMs = 700;
    settings.pitchProfile = PitchProfile::Balanced;
    settings.curveType = ResponseCurve::Logarithmic;
    Buzzer buzzer;
    buzzer.begin();
    fakeUs = 100000;
    buzzer.update(0.2f, settings);
    check(toneRequest.periodMs > 0 && toneRequest.onDurationMs > 0 && !toneRequest.isSinkAlarm,
          "climb updates supply a periodic tone");
    AudioPcm vario;
    vario.render(beeps, 320, toneRequest, 100);
    check(beeps[100] != 0, "climb request produces sound");
    buzzer.update(-3.0f, settings);
    check(toneRequest.isSinkAlarm && toneRequest.periodMs == 0,
          "sink updates supply a continuous alarm");
    buzzer.update(-6.0f, settings);
    check(toneRequest.frequency == 850 && !toneRequest.isSinkAlarm,
          "strong sink retains its distinct safety alarm");
    buzzer.update(1.0f, settings, false);
    check(toneRequest.frequency == 0, "invalid measurements silence the vario");

    settings.enabled = false;
    fakeUs += 10000;
    buzzer.update(3.0f, settings);
    check(fakeDuty == 0 && toneRequest.frequency == 0,
          "disabled audio mutes tones and alarms");
    settings.enabled = true;
    settings.sinkAlarmEnabled = false;
    fakeUs += 10000;
    buzzer.update(-3.0f, settings);
    check(fakeDuty == 0,
          "disabled sink alarm produces no sink tone");

    settings.sinkAlarmEnabled = true;
    settings.pitchProfile = PitchProfile::Bass;
    fakeUs += 10000;
    buzzer.update(5.0f, settings);
    check(toneRequest.frequency == 1400,
          "bass profile reaches 1400 Hz at maximum climb");

    settings.pitchProfile = PitchProfile::Treble;
    fakeUs += 10000;
    buzzer.update(5.0f, settings);
    check(toneRequest.frequency == 2000,
          "treble profile reaches 2000 Hz at maximum climb");

    settings.pitchProfile = PitchProfile::Balanced;
    settings.curveType = ResponseCurve::Linear;
    fakeUs += 10000;
    buzzer.update(2.57f, settings);
    const uint32_t linearFrequency = toneRequest.frequency;
    settings.curveType = ResponseCurve::Logarithmic;
    fakeUs += 10000;
    buzzer.update(2.57f, settings);
    check(toneRequest.frequency != linearFrequency,
          "linear and logarithmic curves produce different midpoint pitches");

    settings.curveType = ResponseCurve::Logarithmic;
    fakeUs += 10000;
    buzzer.update(5.0f, settings);
    check(toneRequest.periodMs == 130,
          "maximum climb uses the configured 130 ms minimum period");
    std::puts("PASS: audio PCM checks");
}
