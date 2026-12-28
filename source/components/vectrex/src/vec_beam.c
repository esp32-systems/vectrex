// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      vec_beam.c
//      Purpose :   The analogue part : what the beam does, as a list of lines
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The beam is at (x,y), which two integrators hold. While RAMP is on they add up their inputs : each cycle x moves by what is in the
//      DAC, and y by what was in it when it was last joined to y's sample and hold, both less the offset, which has one too. ZERO puts them back
//      in the middle, and holds them there. The beam's brightness is held in the same way, and BLANK turns it off.
//
//      Nothing here is done each cycle. The machine says what changes, and when, and between two of those the beam goes in a
//      straight line at a steady speed, so _Advance() moves it in one go. If it was lit that is a line.
//
//      The voltages take a while to follow the 6522's pins, and BLANK doesn't. So changes to them are put in a queue, and used DELAY cycles
//      later. It matters : text, and lines that should meet, are drawn wrongly without it. MAME uses 8.5us for all of them (12.75 cycles).
//
//      A beam that is lit and still is a dot. It is as bright as a line if it stays DOT_CYCLES, which is about what the ROM's Dot does. Every
//      line has a short stop at its start, which would be a dot too, but not as bright as the line that is on it.
//
//      A slow beam is brighter than a quick one, as it lights each place for longer. It is only partly so here, as eyes and
//      phosphor don't see twice the light as twice as bright.
//
//      The lists are in a ring. Core 1 draws the last few that were finished while the next is made, and that one is given up,
//      not finished, if it would write over any that are being drawn. BEAMNewPicture() is called when the program begins one (it starts timer 2, usually).
//      A program that never says is cut into pictures by time.
//

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "common_module.h"
#include "vec_module.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define DELAY           (13)                                                        // Cycles
#define EVENTS          (32)                                                        // Waiting, a power of 2. Each takes the 6809 4 cycles or more
#define FARTHEST        (1 << 17)                                                   // The integrators stop somewhere, well off the screen
#define PIXEL_SCALE     (17740)                                                     // The DAC * cycles, to 16ths of a pixel, * 65536 : 21280 is the top
#define DOT_CYCLES      (32)
#define MOST_DOT        (400)                                                       // of 256 : a dot can be brighter than any line
#define SPEEDS          (384)
#define USUAL_SPEED     (64.0f)                                                     // This one is as bright as it says
#define SHORTEST        (6000)                                                      // Less than this isn't a picture
#define LONGEST         (100000)                                                    // For a program that says when they begin
#define SLICE           (MCH_FRAME)                                                 // and for one that doesn't
#define PEN_SEES        (700)                                                       // How far off the pen sees the beam, in the DAC * cycles : 12 pixels
#define PEN_SHOWN       (150)                                                       // Pictures that a cross is there for, after it moves
#define PEN_ARM         (400)
#define PEN_BRIGHT      (110)
#define LIMIT           (20)                                                        // Pixels off the edge that lines are cut at

enum { DO_RAMP,DO_ZERO,DO_X,DO_Y,DO_OFFSET,DO_BRIGHTNESS };

typedef struct { int64_t time;int16_t what,value; } EVENT;

static EVENT events[EVENTS];
static uint32_t in = 0,out = 0;
static int64_t time = 0;                                                            // How far it has got
static int x = 0,y = 0,inX = 0,inY = 0,offset = 0,brightness = 0;
static bool isRamp = false,isZero = false,isLit = false;
static int colour = BEAM_WHITE;

static struct { bool isOn;int x,y,shown; } pen;                                     // Where it is, in the DAC * cycles, and how long to show it
static BEAMPICTURE pictures[BEAM_PICTURES];
static uint32_t finished = 0;                                                       // Ever. The one being made is this one
static BEAMPICTURE *picture = &pictures[0];
static int64_t began = 0;                                                           // When it was
static int64_t said = 0;                                                            // When the program last started timer 2
static bool saysWhen = false;                                                       // The program says when each begins
static uint16_t gains[SPEEDS];                                                      // Of 256
static struct { int x,y,dx,dy,brightness;int64_t cycles; } last;                    // The last one's end, so it can go on

bool BEAMInitialise(void) {
    for (int i = 0;i < BEAM_PICTURES;i++) {
        #ifdef RUNTIME
        pictures[i].lines = malloc(BEAM_LINES * sizeof(BEAMLINE));
        #else
        pictures[i].lines = heap_caps_malloc(BEAM_LINES * sizeof(BEAMLINE),MALLOC_CAP_8BIT | MALLOC_CAP_SPIRAM);
        #endif
        if (pictures[i].lines == NULL) return false;
    }
    for (int i = 0;i < SPEEDS;i++) {
        float gain = powf(USUAL_SPEED / (i + 1),0.35f);
        gain = (gain < 0.75f) ? 0.75f : (gain > 1.7f) ? 1.7f : gain;
        gains[i] = gain * 256;
    }
    return true;
}

uint32_t KEEPINRAM(BEAMFinished)(void) { return __atomic_load_n(&finished,__ATOMIC_ACQUIRE); }
const BEAMPICTURE *KEEPINRAM(BEAMGet)(uint32_t n) { return &pictures[n % BEAM_PICTURES]; }

// *******************************************************************************************
//
//                                          The lists
//
// *******************************************************************************************

/**
 * @brief      Cut a line at one side. false : none of it is left.
 */
static bool _Cut(float *a,float *b,float *ap,float *bp,float at,bool isLow) {       // a and b are across it, and ap and bp along
    const bool aOut = isLow ? *a < at : *a > at,bOut = isLow ? *b < at : *b > at;
    if (aOut && bOut) return false;
    if (!aOut && !bOut) return true;
    const float where = *ap + (*bp - *ap) * (at - *a) / (*b - *a);
    if (aOut) { *a = at;*ap = where; } else { *b = at;*bp = where; }
    return true;
}

static void _SetEnds(BEAMLINE *l,int x0,int y0,int x1,int y1) {                     // They are on the screen
    l->x0 = x0;l->y0 = y0;l->x1 = x1;l->y1 = y1;
}

#define ACROSS(v)       (SCR_WIDTH * BEAM_UNIT / 2 + (int)(((int64_t)(v) * PIXEL_SCALE) >> 16))
#define DOWN(v)         (SCR_HEIGHT * BEAM_UNIT / 2 - (int)(((int64_t)(v) * PIXEL_SCALE) >> 16))
#define EDGE            (LIMIT * BEAM_UNIT)
#define IS_IN(x,y)      ((x) >= -EDGE && (x) < SCR_WIDTH * BEAM_UNIT + EDGE && (y) >= -EDGE && (y) < SCR_HEIGHT * BEAM_UNIT + EDGE)

/**
 * @brief      Put a line in the list.
 *
 * @param[in]  bright  0 to 255, or more
 */
static void KEEPINRAM(_AddLine)(int fromX,int fromY,int toX,int toY,int bright) {
    int x0 = ACROSS(fromX),y0 = DOWN(fromY),x1 = ACROSS(toX),y1 = DOWN(toY);
    if (!IS_IN(x0,y0) || !IS_IN(x1,y1)) {
        float ax = x0,ay = y0,bx = x1,by = y1;
        if (!_Cut(&ax,&bx,&ay,&by,-EDGE,true) || !_Cut(&ax,&bx,&ay,&by,SCR_WIDTH * BEAM_UNIT + EDGE - 1,false) ||
            !_Cut(&ay,&by,&ax,&bx,-EDGE,true) || !_Cut(&ay,&by,&ax,&bx,SCR_HEIGHT * BEAM_UNIT + EDGE - 1,false)) return;
        x0 = ax;y0 = ay;x1 = bx;y1 = by;
    }
    if (bright > 255) bright = 255;
    if (bright < 4 || picture->count >= BEAM_LINES) return;
    BEAMLINE *l = &picture->lines[picture->count++];
    _SetEnds(l,x0,y0,x1,y1);
    l->brightness = bright;l->colour = colour;
}

/**
 * @brief      Finish the list, and start another.
 */
static void KEEPINRAM(_Finish)(int64_t now,bool isPart) {
    began = now;
    if (pen.shown > 0) {
        pen.shown--;
        const int was = colour;
        colour = BEAM_WHITE;
        _AddLine(pen.x - PEN_ARM,pen.y,pen.x + PEN_ARM,pen.y,PEN_BRIGHT);_AddLine(pen.x,pen.y - PEN_ARM,pen.x,pen.y + PEN_ARM,PEN_BRIGHT);
        colour = was;
    }
    if (SCRIsUsing(finished + 1)) { picture->count = 0;last.brightness = 0;return; } // The drawing is a long way behind.
    picture->isPart = isPart;
    last.brightness = 0;
    MCHSTATISTICS *s = MCHGetStatistics();
    s->pictures++;s->lines = picture->count;
    __atomic_store_n(&finished,finished + 1,__ATOMIC_RELEASE);
    SCRNewPicture();
    picture = &pictures[finished % BEAM_PICTURES];
    picture->count = 0;
}

void KEEPINRAM(BEAMNewPicture)(int64_t now) {
    BEAMRun(now);
    const bool isSo = now - said >= SHORTEST;                                       // (Or the timer is for something else, or it is being set up.)
    said = now;
    if (!isSo) return;
    saysWhen = true;                                                                // If one was cut by time just before this, it goes on into the next.
    if (now - began >= SHORTEST) _Finish(now,false);
}

void KEEPINRAM(BEAMSetColour)(int c) { colour = c;last.brightness = 0; }

// *******************************************************************************************
//
//                                          The beam
//
// *******************************************************************************************

#define KEPT(v)         { if ((v) > FARTHEST) (v) = FARTHEST; else if ((v) < -FARTHEST) (v) = -FARTHEST; }

/**
 * @brief      Does the light pen see it ? If so CA1 goes to 0 and back when it does.
 */
static void KEEPINRAM(_Pen)(int fromX,int fromY,int dx,int dy,int cycles) {
    const float x = pen.x - fromX,y = pen.y - fromY,length = (float)dx * dx + (float)dy * dy;
    float at = (length == 0) ? 0 : (x * dx + y * dy) / length;                      // The nearest it gets, in cycles
    if (at < 0) at = 0;
    if (at > cycles) at = cycles;
    const float ax = x - at * dx,ay = y - at * dy;
    if (ax * ax + ay * ay > (float)PEN_SEES * PEN_SEES) return;
    const int64_t when = time - cycles + (int)at;
    VIASetControlLine(&via6522,VIA_CA1,false,when);
    VIASetControlLine(&via6522,VIA_CA1,true,when + 1);
}

void BEAMPen(bool on,int px,int py,int64_t now) {
    if (px < 0) { BEAMRun(now);pen.isOn = false;return; }                           // Only taken off
    const int newX = (int64_t)(px * BEAM_UNIT - SCR_WIDTH * BEAM_UNIT / 2) * 65536 / PIXEL_SCALE;
    const int newY = (int64_t)(SCR_HEIGHT * BEAM_UNIT / 2 - py * BEAM_UNIT) * 65536 / PIXEL_SCALE;
    if (newX != pen.x || newY != pen.y || on) pen.shown = PEN_SHOWN;
    if (on != pen.isOn) BEAMRun(now);
    pen.x = newX;pen.y = newY;pen.isOn = on;
}
bool KEEPINRAM(BEAMIsPen)(void) { return pen.isOn; }

/**
 * @brief      Move the beam on to a time, with everything as it is.
 */
static void KEEPINRAM(_Advance)(int64_t to) {
    const int cycles = to - time;
    if (cycles <= 0) return;
    time = to;
    const int fromX = x,fromY = y;
    int dx = 0,dy = 0;
    if (isZero) x = y = 0;
    else if (isRamp) {
        dx = inX - offset;dy = inY - offset;
        x += dx * cycles;y += dy * cycles;
        KEPT(x);KEPT(y);
    }
    if (!isLit || brightness <= 0) { last.brightness = 0;return; }
    if (pen.isOn) _Pen(fromX,fromY,dx,dy,cycles);
    if (colour == BEAM_NOTHING) return;                                             // (It is for the other eye.)
    if (isZero) return;                                                             // (Nothing leaves it on while it goes back.)
    const bool goesOn = last.brightness == brightness && last.x == fromX && last.y == fromY && last.dx == dx && last.dy == dy && picture->count > 0;
    if (dx == 0 && dy == 0) {                                                       // A dot. It is brighter the longer it stays.
        if (goesOn) { picture->count--;last.cycles += cycles; }                     // (It is the last one, with no other since.)
        else last.cycles = cycles;
        int64_t gain = last.cycles * 256 / DOT_CYCLES;
        if (gain > MOST_DOT) gain = MOST_DOT;
        const int count = picture->count;
        _AddLine(x,y,x,y,(int)((brightness * 2 * gain) >> 8));
        last.brightness = (picture->count > count) ? brightness : 0;                // (It may be too dim, or off the screen.)
        if (last.brightness == 0 && last.cycles < DOT_CYCLES) last.brightness = 0;
    } else {
        const int ax = abs(dx),ay = abs(dy);
        const int speed = (ax > ay) ? ax + ay * 3 / 8 : ay + ax * 3 / 8;            // Near enough
        const int count = picture->count;
        BEAMLINE *l = &picture->lines[count - 1];
        const int x1 = ACROSS(x),y1 = DOWN(y);
        if (goesOn && IS_IN(x1,y1)) { l->x1 = x1;l->y1 = y1; }
        else {
            _AddLine(fromX,fromY,x,y,(brightness * 2 * gains[(speed >= SPEEDS) ? SPEEDS - 1 : speed]) >> 8);
            last.brightness = (picture->count > count) ? brightness : 0;
        }
    }
    last.x = x;last.y = y;last.dx = dx;last.dy = dy;
}

/**
 * @brief      Do what is due, as far as a time.
 */
static void KEEPINRAM(_Do)(int64_t to) {
    while (out != in && events[out % EVENTS].time <= to) {
        const EVENT *e = &events[out++ % EVENTS];
        _Advance(e->time);
        switch (e->what) {
            case DO_RAMP:       isRamp = e->value;break;
            case DO_ZERO:       isZero = e->value;break;
            case DO_X:          inX = e->value;break;
            case DO_Y:          inY = e->value;break;
            case DO_OFFSET:     offset = e->value;break;
            case DO_BRIGHTNESS: brightness = e->value;break;
        }
    }
    _Advance(to);
}

void KEEPINRAM(BEAMRun)(int64_t now) {
    _Do(now);
    if (now - began >= (saysWhen ? LONGEST : SLICE)) { saysWhen = false;_Finish(now,true); }
}

static void KEEPINRAM(_Later)(int64_t now,int what,int value) {
    if (in - out >= EVENTS) _Do(events[out % EVENTS].time);                         // (It can't be.)
    events[in++ % EVENTS] = (EVENT){ now + DELAY,what,value };
}

void KEEPINRAM(BEAMMove)(int64_t now,bool on) { _Later(now,DO_RAMP,on); }
void KEEPINRAM(BEAMZero)(int64_t now,bool on) { _Later(now,DO_ZERO,on); }
void KEEPINRAM(BEAMX)(int64_t now,int dac) { _Later(now,DO_X,dac); }
void KEEPINRAM(BEAMY)(int64_t now,int dac) { _Later(now,DO_Y,dac); }
void KEEPINRAM(BEAMOffset)(int64_t now,int dac) { _Later(now,DO_OFFSET,dac); }
void KEEPINRAM(BEAMBrightness)(int64_t now,int dac) { _Later(now,DO_BRIGHTNESS,dac); }
void KEEPINRAM(BEAMLight)(int64_t now,bool on) { _Do(now);isLit = on; }

void BEAMGetPosition(int *px,int *py) { *px = ACROSS(x) / BEAM_UNIT;*py = DOWN(y) / BEAM_UNIT; }

void BEAMReset(int64_t now) {
    in = out = 0;time = began = said = now;
    x = y = inX = inY = offset = brightness = 0;
    isRamp = isLit = isZero = saysWhen = false;
    colour = BEAM_WHITE;
    last.brightness = 0;
    picture->count = 0;
}
