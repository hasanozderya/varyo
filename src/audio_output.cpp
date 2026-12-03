#include "audio_output.h"

#include "audio_pcm.h"
#include "config.h"
#include "buzzer.h"
#include "debug_log.h"
#include "shared_state.h"
#include "tunables.h"

#include <driver/i2s_std.h>
#include <freertos/queue.h>
#include <freertos/task.h>

#include <atomic>

namespace {
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
AudioToneRequest request;
AudioClipRequest clipRequest;
std::atomic<bool> taskRunning{false}, channelReady{false};
std::atomic<int> lastError{0};
std::atomic<uint32_t> lastWriteMs{0}, failures{0};
QueueHandle_t audioEvents = nullptr;
struct AudioRequestSnapshot {
    AudioToneRequest tone;
    AudioClipRequest clip;
};
constexpr size_t FRAMES = 128; // 8 ms per block, four DMA blocks

AudioRequestSnapshot snapshot() {
    portENTER_CRITICAL(&mux);
    const AudioRequestSnapshot result{request, clipRequest};
    portEXIT_CRITICAL(&mux);
    return result;
}

esp_err_t openChannel(i2s_chan_handle_t& tx) {
    i2s_chan_config_t channel = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
    channel.dma_desc_num = 4;
    channel.dma_frame_num = FRAMES;
    // If the audio task stalls, DMA sends zeros instead of replaying a tone.
    channel.auto_clear = true;
    esp_err_t error = i2s_new_channel(&channel, &tx, nullptr);
    if (error != ESP_OK)
        return error;
    i2s_std_config_t config{};
    config.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(AudioPcm::SAMPLE_RATE);
    config.slot_cfg =
        I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO);
    config.gpio_cfg.mclk = I2S_GPIO_UNUSED;
    config.gpio_cfg.bclk = (gpio_num_t)Pins::AUDIO_BCLK;
    config.gpio_cfg.ws = (gpio_num_t)Pins::AUDIO_WS;
    config.gpio_cfg.dout = (gpio_num_t)Pins::AUDIO_DATA;
    config.gpio_cfg.din = I2S_GPIO_UNUSED;
    error = i2s_channel_init_std_mode(tx, &config);
    if (error == ESP_OK)
        error = i2s_channel_enable(tx);
    if (error != ESP_OK) {
        i2s_del_channel(tx);
        tx = nullptr;
    }
    return error;
}

void task(void*) {
    int16_t samples[FRAMES];
    esp_err_t previousError = ESP_OK;
    for (;;) {
        i2s_chan_handle_t tx = nullptr;
        esp_err_t error = openChannel(tx);
        if (error == ESP_OK) {
            DebugLog::log("Audio: MAX98357A I2S ready, DATA=4 BCLK=5 WS=6, 16kHz\n");
            previousError = ESP_OK;
            AudioPcm pcm;
            AudioClipPcm clip;
            Buzzer buzzer;
            buzzer.begin();
            uint32_t lastBuzzerMs = 0;
            for (;;) {
                const auto audio = snapshot();
                const uint32_t nowMs = millis();
                if (!clip.render(samples, FRAMES, audio.clip, audio.tone, nowMs)) {
                    pcm.render(samples, FRAMES, audio.tone, nowMs);
                }
                AudioOutput::AudioEvent event;
                int eventPriority = -1;
                AudioOutput::AudioEvent selectedEvent = AudioOutput::AudioEvent::GpsLost;
                while (audioEvents && xQueueReceive(audioEvents, &event, 0) == pdTRUE) {
                    int priority = 0;
                    switch (event) {
                    case AudioOutput::AudioEvent::FlightStarted:
                        priority = 100;
                        break;
                    case AudioOutput::AudioEvent::FlightEnded:
                        priority = 100;
                        break;
                    case AudioOutput::AudioEvent::GpsAcquired:
                        priority = 60;
                        break;
                    case AudioOutput::AudioEvent::GpsLost:
                        priority = 60;
                        break;
                    case AudioOutput::AudioEvent::AltitudeLimitApproaching:
                        priority = 80;
                        break;
                    }
                    if (priority > eventPriority) {
                        eventPriority = priority;
                        selectedEvent = event;
                    }
                }
                if (eventPriority >= 0) {
                    switch (selectedEvent) {
                    case AudioOutput::AudioEvent::FlightStarted:
                        buzzer.playEvent(Buzzer::Event::FlightStarted);
                        break;
                    case AudioOutput::AudioEvent::FlightEnded:
                        buzzer.playEvent(Buzzer::Event::FlightEnded);
                        break;
                    case AudioOutput::AudioEvent::GpsAcquired:
                        buzzer.playEvent(Buzzer::Event::GpsAcquired);
                        break;
                    case AudioOutput::AudioEvent::GpsLost:
                        buzzer.playEvent(Buzzer::Event::GpsLost);
                        break;
                    case AudioOutput::AudioEvent::AltitudeLimitApproaching:
                        buzzer.playEvent(Buzzer::Event::AltitudeLimitApproaching);
                        break;
                    }
                }
                if ((uint32_t)(nowMs - lastBuzzerMs) >= 10) {
                    lastBuzzerMs = nowMs;
                    const VarioState state = SharedState::readFresh(nowMs);
                    const Tunables tunables = TunablesStore::read();
                    if (VarioDebug::MUTE_BUZZER_DURING_DIAG) {
                        buzzer.update(0.0f, tunables.audio);
                    } else {
                        buzzer.update(state.climbRateMps, tunables.audio,
                                      state.outputReady && state.audioReady);
                    }
                }
                size_t written = 0;
                error = i2s_channel_write(tx, samples, sizeof(samples), &written, 100);
                if (error != ESP_OK || written != sizeof(samples)) {
                    if (error == ESP_OK)
                        error = ESP_FAIL;
                    break;
                }
                lastWriteMs = millis();
                channelReady = true;
                lastError = ESP_OK;
            }
            i2s_channel_disable(tx);
            i2s_del_channel(tx);
        }
        channelReady = false;
        lastError = error;
        ++failures;
        if (error != previousError) {
            DebugLog::logf("Audio: I2S error %s; retry in 2 seconds\n", esp_err_to_name(error));
            previousError = error;
        }
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}
} // namespace

AudioOutput::Status AudioOutput::status() {
    return {taskRunning.load(),
            channelReady.load() && (uint32_t)(millis() - lastWriteMs.load()) < 200,
            lastError.load(), failures.load()};
}

bool AudioOutput::begin() {
    if (audioEvents == nullptr)
        audioEvents = xQueueCreate(4, sizeof(AudioEvent));
    const bool ok =
        xTaskCreatePinnedToCore(task, "AudioI2S", 4096, nullptr, 3, nullptr, 1) == pdPASS;
    taskRunning = ok;
    if (!ok)
        lastError = ESP_ERR_NO_MEM;
    return ok;
}

bool AudioOutput::publishEvent(AudioEvent event) {
    return audioEvents != nullptr && xQueueSend(audioEvents, &event, 0) == pdTRUE;
}

void AudioOutput::setTone(uint32_t frequency, int volume) {
    setVarioTone(frequency, volume, 0, 0, false);
}

void AudioOutput::setVarioTone(uint32_t frequency, int volume, uint32_t periodMs,
                              uint32_t onDurationMs, bool isSinkAlarm) {
    const AudioToneRequest next{frequency, constrain(volume, 0, 100), millis(), periodMs,
                                onDurationMs, isSinkAlarm};
    portENTER_CRITICAL(&mux);
    request = next;
    portEXIT_CRITICAL(&mux);
}

void AudioOutput::playClip(const int16_t* samples, size_t sampleCount, int volume) {
    portENTER_CRITICAL(&mux);
    clipRequest.samples = samples;
    clipRequest.sampleCount = samples ? sampleCount : 0;
    clipRequest.volume = constrain(volume, 0, 100);
    clipRequest.startedMs = millis();
    if (++clipRequest.generation == 0)
        ++clipRequest.generation;
    portEXIT_CRITICAL(&mux);
}

void AudioOutput::stopClip() {
    playClip(nullptr, 0, 0);
}
