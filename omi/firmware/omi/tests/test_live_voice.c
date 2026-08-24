/*
 * Host unit test for the live-voice classifier (no Zephyr).
 *
 *   gcc -std=c11 -Wall -Werror -I../src -o test_live_voice \
 *       test_live_voice.c ../src/live_voice.c && ./test_live_voice
 */

#include "../src/lib/core/live_voice.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FRAME LIVE_VOICE_FRAME_SAMPLES
#define PI 3.14159265358979323846

static int g_failures = 0;

static void expect_true(const char *name, bool cond)
{
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", name);
        g_failures++;
    } else {
        printf("ok: %s\n", name);
    }
}

static void fill_sine(int16_t *buf, size_t n, double hz, int amplitude)
{
    for (size_t i = 0; i < n; i++) {
        double s = sin(2.0 * PI * hz * (double)i / 16000.0);
        int v = (int)(s * (double)amplitude);
        if (v > 32767) {
            v = 32767;
        }
        if (v < -32768) {
            v = -32768;
        }
        buf[i] = (int16_t)v;
    }
}

int main(void)
{
    int16_t frame[FRAME];
    live_voice_state_t state;

    memset(frame, 0, sizeof(frame));
    expect_true("silence is not speech", !live_voice_frame_is_speech(frame, FRAME));
    expect_true("silence energy is 0", live_voice_mean_abs(frame, FRAME) == 0);

    fill_sine(frame, FRAME, 200.0, 200);
    expect_true("quiet 200 Hz is below energy floor", !live_voice_frame_is_speech(frame, FRAME));

    fill_sine(frame, FRAME, 50.0, 8000);
    expect_true("loud 50 Hz rumble has too-low ZCR", !live_voice_frame_is_speech(frame, FRAME));

    fill_sine(frame, FRAME, 4000.0, 8000);
    expect_true("loud 4 kHz hiss has too-high ZCR", !live_voice_frame_is_speech(frame, FRAME));

    fill_sine(frame, FRAME, 300.0, 8000);
    expect_true("loud 300 Hz is speech-like", live_voice_frame_is_speech(frame, FRAME));

    fill_sine(frame, FRAME, 1000.0, 8000);
    expect_true("loud 1 kHz is speech-like", live_voice_frame_is_speech(frame, FRAME));

    for (size_t i = 0; i < FRAME; i++) {
        frame[i] = (i % 2 == 0) ? 10000 : -10000;
    }
    expect_true("alternating samples are hiss (ZCR too high)", !live_voice_frame_is_speech(frame, FRAME));

    live_voice_state_reset(&state);
    expect_true("reset hangover is 0", state.hangover == 0);

    fill_sine(frame, FRAME, 1000.0, 8000);
    expect_true("speech opens the gate", live_voice_should_record(&state, frame, FRAME));
    expect_true("speech arms hangover", state.hangover == LIVE_VOICE_HANGOVER_FRAMES);

    memset(frame, 0, sizeof(frame));
    for (int i = 0; i < LIVE_VOICE_HANGOVER_FRAMES; i++) {
        char name[64];
        snprintf(name, sizeof(name), "hangover frame %d still records", i);
        expect_true(name, live_voice_should_record(&state, frame, FRAME));
    }
    expect_true("hangover exhausted", state.hangover == 0);
    expect_true("silence after hangover is dropped", !live_voice_should_record(&state, frame, FRAME));

    fill_sine(frame, FRAME, 1000.0, 8000);
    expect_true("process-wide gate opens on speech", live_voice_gate_frame(frame, FRAME));
    memset(frame, 0, sizeof(frame));
    expect_true("process-wide hangover records silence", live_voice_gate_frame(frame, FRAME));
    live_voice_reset();
    expect_true("process-wide reset drops subsequent silence", !live_voice_gate_frame(frame, FRAME));

    live_voice_state_reset(NULL);
    expect_true("reset(NULL) is a no-op", true);
    expect_true("empty buffer energy is 0", live_voice_mean_abs(frame, 0) == 0);
    expect_true("null buffer is not speech", !live_voice_frame_is_speech(NULL, FRAME));

    if (g_failures != 0) {
        fprintf(stderr, "%d failure(s)\n", g_failures);
        return 1;
    }
    printf("all tests passed\n");
    return 0;
}
