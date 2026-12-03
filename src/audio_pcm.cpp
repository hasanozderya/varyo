#include "audio_pcm.h"

#include <math.h>

AudioPcm::AudioPcm() {
    for (int i = 0; i <= 256; ++i)
        sine_[i] = sinf(6.28318530718f * i / 256.0f);
}

void AudioPcm::render(int16_t* mono, size_t frames, const AudioToneRequest& request,
                      uint32_t nowMs) {
    uint32_t frequency = request.effectiveFrequency(nowMs);
    int volume = request.volume;
    const bool audible = frequency >= 150 && frequency <= 5000 && volume > 0;
    if (audible) {
        frequency_ = frequency;
        sinkAlarm_ = request.isSinkAlarm;
    }
    if (volume > 100)
        volume = 100;
    const bool periodic = audible && !request.isSinkAlarm && request.periodMs > 0;
    if (!periodic || !periodic_)
        cycleSampleCounter_ = 0;
    periodic_ = periodic;
    const uint64_t periodSamples = (uint64_t)request.periodMs * SAMPLE_RATE / 1000;
    const uint64_t onSamples = (uint64_t)request.onDurationMs * SAMPLE_RATE / 1000;
    const float step = 1.0f / (AudioTuning::FADE_MS * 0.001f * SAMPLE_RATE);
    const float phaseStep = 256.0f * frequency_ / SAMPLE_RATE;
    for (size_t i = 0; i < frames; ++i) {
        bool gateOpen = audible;
        if (periodic) {
            if (cycleSampleCounter_ >= periodSamples)
                cycleSampleCounter_ = 0;
            gateOpen = periodSamples > 0 && cycleSampleCounter_ < onSamples;
            ++cycleSampleCounter_;
        }
        const float target = gateOpen ? 1.0f : 0.0f;
        if (audible) {
            const float targetVolume = volume / 100.0f;
            if (amplitude_ == 0)
                volume_ = targetVolume;
            else if (volume_ < targetVolume)
                volume_ = fminf(volume_ + step, targetVolume);
            else if (volume_ > targetVolume)
                volume_ = fmaxf(volume_ - step, targetVolume);
        }
        if (amplitude_ < target)
            amplitude_ = fminf(amplitude_ + step, target);
        else if (amplitude_ > target)
            amplitude_ = fmaxf(amplitude_ - step, target);
        const unsigned index = (unsigned)phase_;
        float wave = sine_[index] + (sine_[index + 1] - sine_[index]) * (phase_ - index);
        if (frequency_ * 2 < SAMPLE_RATE / 2) {
            float secondPhase = phase_ * 2;
            if (secondPhase >= 256)
                secondPhase -= 256;
            const unsigned secondIndex = (unsigned)secondPhase;
            wave += AudioTuning::HARMONIC_2ND_MIX *
                    (sine_[secondIndex] + (sine_[secondIndex + 1] - sine_[secondIndex]) *
                                              (secondPhase - secondIndex));
        }
        if (sinkAlarm_ && frequency_ * 3 < SAMPLE_RATE / 2) {
            float thirdPhase = phase_ * 3;
            if (thirdPhase >= 512)
                thirdPhase -= 512;
            else if (thirdPhase >= 256)
                thirdPhase -= 256;
            const unsigned thirdIndex = (unsigned)thirdPhase;
            wave += 0.15f * (sine_[thirdIndex] +
                             (sine_[thirdIndex + 1] - sine_[thirdIndex]) *
                                 (thirdPhase - thirdIndex));
        }
        const float value =
            fmaxf(-0.98f,
                  fminf(0.98f, wave * 0.8f * AudioTuning::MASTER_GAIN * amplitude_ * volume_));
        const int16_t sample = (int16_t)lroundf(value * 32767.0f);
        mono[i] = sample;
        phase_ += phaseStep;
        if (phase_ >= 256)
            phase_ -= 256;
    }
}

void AudioPcm::render(int16_t* mono, size_t frames, uint32_t frequency, int volume) {
    const AudioToneRequest request{frequency, volume, 0};
    render(mono, frames, request, 0);
}

bool AudioClipPcm::render(int16_t* mono, size_t frames, const AudioClipRequest& clip,
                          const AudioToneRequest& tone, uint32_t nowMs) {
    if (clip.generation != generation_) {
        generation_ = clip.generation;
        const bool recent = (uint32_t)(nowMs - clip.startedMs) < 200;
        samples_ = recent ? clip.samples : nullptr;
        count_ = clip.sampleCount;
        position_ = 0;
        volume_ = clip.volume;
    }
    if (!tone.fresh(nowMs) || tone.volume <= 0 || volume_ <= 0)
        samples_ = nullptr;
    if (!samples_ || position_ >= count_)
        return false;
    const int volume = tone.volume < volume_ ? tone.volume : volume_;
    const int clamped = volume > 100 ? 100 : volume;
    for (size_t i = 0; i < frames; ++i) {
        const int16_t value =
            position_ < count_ ? (int16_t)((int32_t)samples_[position_++] * clamped / 100) : 0;
        mono[i] = value;
    }
    if (position_ >= count_)
        samples_ = nullptr;
    return true;
}
