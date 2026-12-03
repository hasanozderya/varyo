#include "buzzer.h"

#include "audio_output.h"
#include "config.h"
#include "generated/voice_prompts.h"

#include <math.h>

void Buzzer::begin() {
    pendingVoice_ = nullptr;
    pendingVoiceSamples_ = 0;
    notificationTone_ = NotificationTone::None;
    AudioOutput::stopClip();
    tone(0, 0);
}
void Buzzer::playEvent(Event event) {
    AudioOutput::stopClip();
    pendingVoice_ = nullptr;
    pendingVoiceSamples_ = 0;
    notificationTone_ = NotificationTone::None;
    switch (event) {
    case Event::FlightStarted:
        pendingVoice_ = VoicePrompts::FLIGHT_STARTED;
        pendingVoiceSamples_ = VoicePrompts::FLIGHT_STARTED_COUNT;
        break;
    case Event::FlightEnded:
        pendingVoice_ = VoicePrompts::FLIGHT_ENDED;
        pendingVoiceSamples_ = VoicePrompts::FLIGHT_ENDED_COUNT;
        break;
    case Event::GpsAcquired:
        notificationTone_ = NotificationTone::GpsAcquired;
        notificationSinceMs_ = millis();
        break;
    case Event::GpsLost:
        notificationTone_ = NotificationTone::GpsLost;
        notificationSinceMs_ = millis();
        break;
    case Event::AltitudeLimitApproaching:
        pendingVoice_ = VoicePrompts::ALTITUDE_LIMIT_APPROACHING;
        pendingVoiceSamples_ = VoicePrompts::ALTITUDE_LIMIT_APPROACHING_COUNT;
        break;
    }
}
void Buzzer::tone(uint32_t frequency, int volume) {
    if (volume == 0)
        frequency = 0;
    AudioOutput::setTone(frequency, volume);
}
void Buzzer::update(float v, const AudioParams& p, bool valid) {
    const uint32_t ms = millis();
    if (!p.enabled || p.volume == 0) {
        mode_ = Mode::Quiet;
        modeSinceMs_ = ms;
        pendingVoice_ = nullptr;
        pendingVoiceSamples_ = 0;
        notificationTone_ = NotificationTone::None;
        AudioOutput::stopClip();
        tone(0, 0);
        return;
    }
    const float h = p.hysteresisMps;
    Mode next = Mode::Quiet;
    if (!valid || !isfinite(v))
        next = Mode::Fault;
    else if (p.sinkAlarmEnabled && p.strongSinkMps < 0 &&
             v < p.strongSinkMps + (mode_ == Mode::Alarm ? h : 0))
        next = Mode::Alarm;
    else if (p.sinkAlarmEnabled &&
             v < p.sinkAlarmMps + (mode_ == Mode::Sink ? h : 0))
        next = Mode::Sink;
    else if (v > fmaxf(0, p.climbDeadbandMps - (mode_ == Mode::Climb ? h : 0)))
        next = Mode::Climb;
    else if (p.weakLift && v > -0.3f)
        next = Mode::Weak;
    if (next != mode_) {
        mode_ = next;
        modeSinceMs_ = ms;
        if (mode_ == Mode::Fault || mode_ == Mode::Alarm) {
            pendingVoice_ = nullptr;
            pendingVoiceSamples_ = 0;
            notificationTone_ = NotificationTone::None;
            AudioOutput::stopClip();
        }
    }
    if (mode_ == Mode::Fault) {
        notificationTone_ = NotificationTone::None;
        if (pendingVoice_) {
            pendingVoice_ = nullptr;
            pendingVoiceSamples_ = 0;
            AudioOutput::stopClip();
        }
        // A short double chirp after 3 seconds, then every 10 seconds.
        const uint32_t elapsed = ms - modeSinceMs_;
        const uint32_t phase = elapsed >= 3000 ? (elapsed - 3000) % 10000 : 1000;
        tone(phase < 120 ? 900 : phase >= 240 && phase < 360 ? 450 : 0, p.volume);
        return;
    }
    if (mode_ == Mode::Alarm) {
        notificationTone_ = NotificationTone::None;
        if (pendingVoice_) {
            pendingVoice_ = nullptr;
            pendingVoiceSamples_ = 0;
            AudioOutput::stopClip();
        }
        tone(((ms - modeSinceMs_) / 200) % 2 ? 450 : 850, p.volume);
        return;
    }
    if (pendingVoice_) {
        AudioOutput::playClip(pendingVoice_, pendingVoiceSamples_, p.volume);
        pendingVoice_ = nullptr;
        pendingVoiceSamples_ = 0;
    }
    if (notificationTone_ != NotificationTone::None) {
        const uint32_t elapsed = ms - notificationSinceMs_;
        uint32_t frequency = 0;
        bool finished = false;
        if (notificationTone_ == NotificationTone::GpsAcquired) {
            // Short ascending double chirp: stable GPS fix acquired.
            if (elapsed < 90)
                frequency = 850;
            else if (elapsed < 150)
                frequency = 0;
            else if (elapsed < 270)
                frequency = 1350;
            else
                finished = true;
        } else {
            // Longer descending double chirp: stable GPS fix lost.
            if (elapsed < 160)
                frequency = 700;
            else if (elapsed < 250)
                frequency = 0;
            else if (elapsed < 500)
                frequency = 350;
            else
                finished = true;
        }
        if (!finished) {
            tone(frequency, p.volume);
            return;
        }
        notificationTone_ = NotificationTone::None;
    }
    if (mode_ == Mode::Quiet) {
        tone(0, p.volume);
        return;
    }
    if (mode_ == Mode::Sink) {
        const float t =
            constrain((p.sinkAlarmMps - v) / fmaxf(1.0f, fabsf(p.sinkAlarmMps)), 0.0f, 1.0f);
        const int minimumSinkHz = min(p.sinkToneHz, 350);
        AudioOutput::setVarioTone((uint32_t)(p.sinkToneHz - t * (p.sinkToneHz - minimumSinkHz)),
                                  p.volume, 0, 0, true);
        return;
    }
    float t =
        constrain((v - p.climbDeadbandMps) / (p.climbMaxMps - p.climbDeadbandMps), 0.0f, 1.0f);
    if (p.curveType == ResponseCurve::Logarithmic)
        t = log1pf(4.0f * t) / log1pf(4.0f);

    int profileMinHz = 480;
    int profileMaxHz = 1650;
    if (p.pitchProfile == PitchProfile::Bass) {
        profileMinHz = 420;
        profileMaxHz = 1400;
    } else if (p.pitchProfile == PitchProfile::Treble) {
        profileMinHz = 600;
        profileMaxHz = 2000;
    }
    const uint32_t frequency =
        mode_ == Mode::Weak
            ? profileMinHz
            : (uint32_t)(profileMinHz + t * (profileMaxHz - profileMinHz));
    const int periodMinMs =
        constrain(p.periodMinMs, 100, 250);
    const uint32_t periodMs =
        mode_ == Mode::Weak
            ? 1200
            : (uint32_t)(p.periodMaxMs - t * (p.periodMaxMs - periodMinMs));
    const uint32_t onMs =
        mode_ == Mode::Weak ? 65 : (uint32_t)(periodMs * AudioTuning::BEEP_DUTY_FRACTION);
    AudioOutput::setVarioTone(frequency, p.volume, periodMs, onMs, false);
}
