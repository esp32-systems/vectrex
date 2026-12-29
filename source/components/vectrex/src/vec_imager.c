// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      vec_imager.c
//      Purpose :   The 3D Imager : its wheel, and what each eye would see
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      It is a pair of goggles with a wheel in front, which a motor turns. Half of the wheel is black, so one eye sees at a time, and the other
//      half has three colours. The game turns the motor on and off with bit 6 of the AY-3-8912's port, and a hole in the wheel tells it each
//      turn, on bit 7 and the 6522's CA1. It keeps the wheel in step with its pictures, and draws what is to be red when the red goes past.
//
//      The first half of a turn is the right eye's, and the second the left's. Where the colours change is different for Mine Storm's wheel. How
//      quickly the motor turns it is a guess, but the game measures it, so it needn't be right.
//
//      It mustn't be too strong, or the wheel too free. To keep its speed the motor is on for about 40% of each turn here. If only 13% is
//      enough, 3-D Mine Storm (which counts how much of a turn to leave it off for, in a byte) can go past 255 and back to 0 after it is late a
//      few times. Then it has it on nearly all the time, the wheel is much too quick for it, and it never finishes laying its mines.
//
//      It is always plugged in. The motor only turns for a program that sends it pulses, and has the 6522 interrupt it for the
//      hole. (Narrow Escape 2-D, which somebody changed, still sends them.)
//

#include "common_module.h"
#include "vec_module.h"

#define DRIVE           (30.0f)                                                     // Turns a second, more each second, when it is still
#define FASTEST         (40.0f)                                                     // Turns a second
#define DRAG            (0.2f)                                                      // Of its speed, lost each second
#define SLOWEST         (6.0f)                                                      // Slower than this, the picture is as if it weren't there
#define HOLE            (1.0f / 180)                                                // Of a turn
#define GIVES_UP        (MCH_CLOCK / 2)                                             // Without a pulse for so long, it isn't a game that uses it
#define PULSES          (8)                                                         // and it is after this many

static const struct { float at[3];uint8_t colours[3]; } wheels[] = {                // Where each colour begins, in the half
    { { 0,0.1631f,0.3305f },{ BEAM_BLUE,BEAM_GREEN,BEAM_RED } },
    { { 0,0.1692f,0.2086f },{ BEAM_BLUE,BEAM_RED,BEAM_GREEN } }                     // 3-D Mine Storm's
};

static const char *const names[IMG_VIEWS] = { "One eye","Both eyes","Red and cyan" };
static int view = 0;
static float angle = 0,speed = 0;                                                   // Of a turn, and turns a second
static int64_t last = 0,lastPulse = 0;
static bool isDriven = false;
static int pulses = 0;
static int colourNow = BEAM_WHITE;

void IMGSetView(int n) { view = n;SCRNewColours(); }
int IMGGetView(void) { return view; }
const char *IMGViewName(int n) { return names[n]; }
bool IMGIsTurning(void) { return pulses >= PULSES && speed >= SLOWEST; }
bool KEEPINRAM(IMGIsHole)(void) { return pulses >= PULSES && angle < HOLE; }
int IMGSpeed(void) { return speed * 100; }

void IMGReset(int64_t now) {
    angle = speed = 0;last = lastPulse = now;
    isDriven = false;pulses = 0;
    colourNow = BEAM_WHITE;
}

static int KEEPINRAM(_Colour)(void) {
    if (!IMGIsTurning()) return BEAM_WHITE;
    const bool isLeft = angle >= 0.5f;
    if (view == 0 && isLeft) return BEAM_NOTHING;
    if (view == 2) return isLeft ? BEAM_RED : BEAM_CYAN;
    const int wheel = cartridge.isMineStorm3D ? 1 : 0;
    const float at = isLeft ? angle - 0.5f : angle;
    return wheels[wheel].colours[(at >= wheels[wheel].at[2]) ? 2 : (at >= wheels[wheel].at[1]) ? 1 : 0];
}

/**
 * @brief      Turn the wheel as far as a time.
 */
void KEEPINRAM(IMGRun)(int64_t now) {
    if (pulses == 0) { last = now;return; }
    const float t = (now - last) * (1.0f / MCH_CLOCK);
    last = now;
    if (now - lastPulse > GIVES_UP) { pulses = 0;speed = 0;angle = 0.25f;isDriven = false; }
    else {
        angle += speed * t;
        while (angle >= 1.0f) angle -= 1.0f;
        speed += ((isDriven ? DRIVE * (1.0f - speed / FASTEST) : 0) - DRAG * speed) * t;
    }
    const int c = _Colour();
    if (c != colourNow) { BEAMRun(now);BEAMSetColour(c);colourNow = c; }
}

/**
 * @brief      The AY-3-8912's port's bit 6. 0 drives the motor.
 */
void KEEPINRAM(IMGMotor)(int64_t now,bool drives) {
    if (drives == isDriven) return;
    IMGRun(now);
    isDriven = drives;
    if (!drives) return;
    if (now - lastPulse > GIVES_UP) pulses = 0;
    lastPulse = now;
    if (pulses < PULSES) pulses++;
}

/**
 * @brief      How many cycles until something changes : the hole, the colour or the eye.
 */
int KEEPINRAM(IMGNext)(void) {
    if (pulses == 0) return IMG_NEVER;
    const float *at = wheels[cartridge.isMineStorm3D ? 1 : 0].at;
    float next = 1.0f;
    const float places[] = { HOLE,at[1],at[2],0.5f,0.5f + at[1],0.5f + at[2] };
    for (int i = 0;i < 6;i++) if (places[i] > angle) { next = places[i];break; }
    if (speed < 0.5f) return MCH_FRAME;
    const int cycles = (next - angle) / speed * MCH_CLOCK + 1;
    return (cycles > MCH_FRAME) ? MCH_FRAME : cycles;
}
