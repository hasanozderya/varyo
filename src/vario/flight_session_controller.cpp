#include "flight_session_controller.h"

#include "audio_output.h"
#include "config.h"

void FlightSessionController::begin() {
    audioFlightMode_ = flight_.mode();
}

FlightSessionSnapshot FlightSessionController::update(uint32_t nowMs, bool outputReady,
                                                      float flightDetectionVario, bool groundStable,
                                                      const GpsState& gps, float altitudeM,
                                                      float outputVario, const Tunables& tunables) {
    return update(nowMs, outputReady, flightDetectionVario, groundStable, true, gps, altitudeM,
                  outputVario, tunables);
}

FlightSessionSnapshot FlightSessionController::update(uint32_t nowMs, bool outputReady,
                                                      float flightDetectionVario, bool groundStable,
                                                      bool audioReady, const GpsState& gps,
                                                      float altitudeM, float outputVario,
                                                      const Tunables& tunables) {
    const int flightRequest = FlightControl::takeRequest();
    if (flightRequest > 0 && outputReady)
        flight_.start(nowMs);
    if (flightRequest < 0)
        flight_.stop(nowMs);
    flight_.update(nowMs, outputReady, flightDetectionVario, groundStable, gps.motionValid,
                   gps.speedMps);

    const FlightMode currentMode = flight_.mode();
    bool flightVoiceTriggered = false;
    if (currentMode != audioFlightMode_) {
        if (currentMode == FlightMode::Flying) {
            flightVoiceTriggered = true;
            if (audioReady && !VarioDebug::MUTE_BUZZER_DURING_DIAG) {
                AudioOutput::publishEvent(AudioOutput::AudioEvent::FlightStarted);
            }
        } else if (audioFlightMode_ == FlightMode::Flying && currentMode == FlightMode::Landed) {
            flightVoiceTriggered = true;
            if (audioReady && !VarioDebug::MUTE_BUZZER_DURING_DIAG) {
                AudioOutput::publishEvent(AudioOutput::AudioEvent::FlightEnded);
            }
        }
        audioFlightMode_ = currentMode;
    }

    const GpsAudioState::Event gpsEvent = gpsAudio_.update(nowMs, gps.fix);
    bool notificationPlayed = flightVoiceTriggered;
    if (!notificationPlayed && audioReady && !VarioDebug::MUTE_BUZZER_DURING_DIAG) {
        if (gpsEvent == GpsAudioState::Event::Acquired) {
            AudioOutput::publishEvent(AudioOutput::AudioEvent::GpsAcquired);
            notificationPlayed = true;
        } else if (gpsEvent == GpsAudioState::Event::Lost) {
            AudioOutput::publishEvent(AudioOutput::AudioEvent::GpsLost);
            notificationPlayed = true;
        }
    }
    if (!notificationPlayed && audioReady &&
        altitudeAlert_.update(
            tunables.audio.altitudeAlertEnabled, currentMode == FlightMode::Flying, outputReady,
            altitudeM, tunables.audio.altitudeLimitM, tunables.audio.altitudeWarningMarginM) &&
        !VarioDebug::MUTE_BUZZER_DURING_DIAG) {
        AudioOutput::publishEvent(AudioOutput::AudioEvent::AltitudeLimitApproaching);
    }

    return {currentMode, flight_.session(), flight_.durationMs(nowMs)};
}
