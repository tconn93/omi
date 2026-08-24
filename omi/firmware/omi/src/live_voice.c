/*
 * Copyright (c) 2026 Omi Inc.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include "lib/core/live_voice.h"

#include <stddef.h>
#include <stdint.h>

static live_voice_state_t g_live_voice_state;

void live_voice_state_reset(live_voice_state_t *state)
{
    if (state == NULL) {
        return;
    }
    state->hangover = 0;
}

void live_voice_reset(void)
{
    live_voice_state_reset(&g_live_voice_state);
}

uint32_t live_voice_mean_abs(const int16_t *pcm, size_t n)
{
    if (pcm == NULL || n == 0) {
        return 0;
    }

    uint64_t sum = 0;
    for (size_t i = 0; i < n; i++) {
        int32_t s = pcm[i];
        sum += (uint32_t) (s < 0 ? -s : s);
    }
    return (uint32_t) (sum / n);
}

uint32_t live_voice_zero_crossings(const int16_t *pcm, size_t n)
{
    if (pcm == NULL || n < 2) {
        return 0;
    }

    uint32_t zcr = 0;
    for (size_t i = 1; i < n; i++) {
        if ((pcm[i - 1] ^ pcm[i]) < 0) {
            zcr++;
        }
    }
    return zcr;
}

bool live_voice_frame_is_speech(const int16_t *pcm, size_t n)
{
    uint32_t energy = live_voice_mean_abs(pcm, n);
    if (energy < LIVE_VOICE_ENERGY_MIN) {
        return false;
    }

    uint32_t zcr = live_voice_zero_crossings(pcm, n);
    return zcr >= LIVE_VOICE_ZCR_MIN && zcr <= LIVE_VOICE_ZCR_MAX;
}

bool live_voice_should_record(live_voice_state_t *state, const int16_t *pcm, size_t n)
{
    if (state == NULL) {
        return live_voice_frame_is_speech(pcm, n);
    }

    if (live_voice_frame_is_speech(pcm, n)) {
        state->hangover = LIVE_VOICE_HANGOVER_FRAMES;
        return true;
    }

    if (state->hangover > 0) {
        state->hangover--;
        return true;
    }

    return false;
}

bool live_voice_gate_frame(const int16_t *pcm, size_t n)
{
    return live_voice_should_record(&g_live_voice_state, pcm, n);
}
