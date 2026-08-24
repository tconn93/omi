#ifndef LIVE_VOICE_H
#define LIVE_VOICE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * On-device "live human voice" gate.
 *
 * 100 ms frames @ 16 kHz (1600 samples), matching MIC_BUFFER_SAMPLES.
 * Heuristic (not a neural VAD): near-field speech is louder than the T5838
 * AAD energy floor and has a speech-like zero-crossing rate. Distant TV,
 * rumble, and hiss are dropped. A hangover keeps word endings from clipping.
 *
 * This header is Zephyr-free so the classifier can be unit-tested on host.
 */

#define LIVE_VOICE_FRAME_SAMPLES 1600
/* Mean |sample|. AAD silence sleep uses 250; this is stricter (near / live). */
#define LIVE_VOICE_ENERGY_MIN 400
/* Zero-crossings per 1600-sample frame (~2.5% to ~31%). */
#define LIVE_VOICE_ZCR_MIN 40
#define LIVE_VOICE_ZCR_MAX 500
/* Extra frames forwarded after the last speech-classified frame (~500 ms). */
#define LIVE_VOICE_HANGOVER_FRAMES 5

typedef struct {
    uint8_t hangover;
} live_voice_state_t;

void live_voice_state_reset(live_voice_state_t *state);

/** Reset the process-wide hangover used by the mic path. */
void live_voice_reset(void);

uint32_t live_voice_mean_abs(const int16_t *pcm, size_t n);
uint32_t live_voice_zero_crossings(const int16_t *pcm, size_t n);

/** True if this frame looks like near-field speech (no hangover). */
bool live_voice_frame_is_speech(const int16_t *pcm, size_t n);

/** True if this frame should be recorded (speech or hangover). */
bool live_voice_should_record(live_voice_state_t *state, const int16_t *pcm, size_t n);

/** Process-wide gate used by mic.c. */
bool live_voice_gate_frame(const int16_t *pcm, size_t n);

#endif /* LIVE_VOICE_H */
