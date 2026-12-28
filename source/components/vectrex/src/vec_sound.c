// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      vec_sound.c
//      Purpose :   The sound : the AY-3-8912, and the DAC when it is joined to the loudspeaker
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The machine puts what happens in a queue, with the time of each, and the sound's own task does it that much later. (The queue
//      is the ColecoVision's.)
//
//      The chip's clock is the 6809's, 1.5MHz. It is worked out in steps of 8 of those, about 4 for each sample.
//

#include <stdlib.h>
#include "common_module.h"
#include "vec_module.h"
#include "ay8912_module.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define EVENTS          (8192)                                                      // A power of 2
#define BEHIND_MS       (36)                                                        // More than a frame and a block
#define MOST_MS         (120)                                                       // Any more, and miss some out
#define RESET           (0x100)                                                     // Not a register of the chip : turn it off and on
#define FROM_DAC        (0x101)                                                     // The DAC's level
#define CHIP_LOUD       (24000.0f)                                                  // All three voices at their loudest
#define DAC_LOUD        (12000.0f)

typedef struct { uint32_t time;uint16_t what;int16_t data; } EVENT;

static EVENT *events;
static uint32_t in = 0,out = 0;
static uint32_t machineTime = 0;                                                    // How far the machine has got
static uint32_t playTime = 0;                                                       // How far the sound has
static float playPart = 0.0f;                                                       // and part of a cycle
static int rate = 48000;
static AY8912 chip;
static float level = 0.0f,dac = 0.0f;                                               // Of the chip, and the DAC
static int over = 0;                                                                // Cycles that haven't made a step

#define GET(v)          __atomic_load_n(&(v),__ATOMIC_ACQUIRE)
#define SET(v,n)        __atomic_store_n(&(v),n,__ATOMIC_RELEASE)

bool AUDInitialise(int sampleRate) {
    #ifdef RUNTIME
    events = malloc(sizeof(EVENT) * EVENTS);
    #else
    events = heap_caps_malloc(sizeof(EVENT) * EVENTS,MALLOC_CAP_SPIRAM);
    #endif
    rate = sampleRate;
    AYReset(&chip);
    return events != NULL;
}

static void KEEPINRAM(_Queue)(uint16_t what,int16_t data,int64_t now) {
    if (events == NULL || in - GET(out) >= EVENTS) return;                          // (Full : it is running flat out.)
    events[in % EVENTS] = (EVENT){ (uint32_t)now,what,data };
    SET(in,in + 1);
}

void KEEPINRAM(AUDWrite)(int reg,uint8_t data,int64_t now) { _Queue(reg,data,now); }
void KEEPINRAM(AUDLevel)(int value,int64_t now) { _Queue(FROM_DAC,value,now); }
void AUDReset(int64_t now) { _Queue(RESET,0,now); }
void KEEPINRAM(AUDAdvance)(int64_t now) { SET(machineTime,(uint32_t)now); }

static void KEEPINRAM(_Do)(const EVENT *e) {
    if (e->what == RESET) { AYReset(&chip);dac = 0.0f; }
    else if (e->what == FROM_DAC) dac = e->data * (DAC_LOUD / 128);
    else AYWrite(&chip,e->what,e->data);
}

/**
 * @brief      A sample, with all that has happened before then.
 */
static float KEEPINRAM(_Sample)(uint32_t until) {
    while (out != GET(in) && (int32_t)(events[out % EVENTS].time - until) <= 0) { _Do(&events[out % EVENTS]);SET(out,out + 1); }
    over += until - playTime;
    playTime = until;
    if (over >= AY_STEP_CLOCKS) { level = AYRun(&chip,over / AY_STEP_CLOCKS) * CHIP_LOUD;over %= AY_STEP_CLOCKS; }
    return level + dac;
}

void AUDFill(int16_t *stereo,int frames) {
    static float average = 0.0f,steady = 0.0f;
    const uint32_t now = GET(machineTime);
    const float usual = (float)MCH_CLOCK * BEHIND_MS / 1000;
    int32_t behind = (int32_t)(now - playTime);
    if (behind > MCH_CLOCK / 1000 * MOST_MS || behind < 0 || average == 0.0f) {     // Faster than real, or restarted
        playTime = now - (uint32_t)usual;
        while (out != GET(in) && (int32_t)(events[out % EVENTS].time - playTime) <= 0) { _Do(&events[out % EVENTS]);SET(out,out + 1); }
        behind = usual;average = usual;
    }
    average += ((float)behind - average) * 0.02f;
    float change = (average - usual) * (0.015f / (usual / 2));
    change = (change > 0.015f) ? 0.015f : (change < -0.015f) ? -0.015f : change;
    const float step = (float)MCH_CLOCK / rate * (1.0f + change);
    for (;frames > 0;frames--) {
        playPart += step;
        const uint32_t cycles = playPart;
        playPart -= cycles;
        const bool isRunning = (int32_t)(now - playTime) > (int32_t)cycles;         // (Stopped : the same goes on.)
        const float y = isRunning ? _Sample(playTime + cycles) : level + dac;
        steady += (y - steady) * 0.002f;                                            // Nothing below about 15Hz
        const float s = y - steady;
        const int16_t v = (s > 32000.0f) ? 32000 : (s < -32000.0f) ? -32000 : s;
        *stereo++ = v;*stereo++ = v;
    }
}

/**
 * @brief      The samples as far as the machine has got, at exactly their rate, and with nothing filtered : for tests.
 */
int AUDTake(int16_t *stereo,int most) {
    int count = 0;
    for (;count < most;count++) {
        const float next = playPart + (float)MCH_CLOCK / rate;
        const uint32_t cycles = next;
        if ((int32_t)(GET(machineTime) - playTime) <= (int32_t)cycles) break;
        playPart = next - cycles;
        stereo[count * 2] = stereo[count * 2 + 1] = _Sample(playTime + cycles);
    }
    return count;
}
