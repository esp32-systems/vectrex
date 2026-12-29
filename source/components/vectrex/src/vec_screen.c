// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      vec_screen.c
//      Purpose :   Drawing the beam's lines on the display. It has its own task, on core 1.
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The picture is 576 x 720, upright in the middle of the display. It is drawn when the machine has finished a list of lines (vec_beam.c), with
//      the two lists before that one as well, dimmer : that is the fade. Reading the frame buffer to fade what is in it would be slower.
//
//      It is done in 45 bands of 16 lines, from the top. A band is a byte for each pixel, its brightness, in internal RAM. Each
//      line is in a list for the band that it starts in, and then in those being drawn until the band it ends in. For each pixel along its
//      length, TAPS pixels across it are lit, by a table of how bright each is for where the line really is, in 16ths of a pixel, and for its slope : this
//      is what makes the edges soft. The brighter is kept where lines cross, so the end of one and the start of the next are no brighter.
//
//      If any line has a colour, for the 3D Imager, the lowest two bits of the byte are which, and the rest its brightness. For red and cyan
//      glasses the byte is two brightnesses instead, red's in the high 4 bits and cyan's in the low, as something that both eyes see in the same
//      place has to be there for both. It is then white.
//
//      Then the band goes to the frame buffer, but only those of its tiles, 16 x 16, that have something in them, or
//      had last time. Most have neither.
//
//      On the PC there is no task : a picture is drawn at once.
//

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "common_module.h"
#include "display_module.h"
#include "vec_module.h"
#ifndef RUNTIME
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#endif

#define LISTS           (3)                                                         // Drawn together
#define TILE            (16)
#define BANDS           (SCR_HEIGHT / TILE)
#define TILES           (SCR_WIDTH / TILE)
#define LEFT            ((DSP_WIDTH - SCR_WIDTH) / 2)
#define TAPS            (6)                                                         // Pixels across a line : 2 before the one it is in, and 3 after
#define BEFORE          (2)
#define SPARE           (8)                                                         // Pixels each side of a band, and lines above and below : what is
#define BAND_WIDTH      (SCR_WIDTH + 2 * SPARE)                                     // drawn there isn't seen
#define BAND_HEIGHT     (TILE + 2 * SPARE)
#define PHASES          (16)
#define SLOPES          (8)
#define NONE            (0xFFFF)

static const struct { const char *name;uint8_t part,whole[LISTS]; } fades[SCR_FADES] = { // How bright each list is, of 255. part is for the one before,
    { "None",0,{ 255,0,0 } },{ "Short",160,{ 255,60,0 } },{ "Usual",200,{ 255,96,32 } },{ "Long",255,{ 255,160,96 } } // when they are cut by time
};
static const struct { const char *name;float width,glow,far; } glows[SCR_GLOWS] = {
    { "Sharp",0.62f,0.0f,1.0f },{ "Slight",0.75f,0.13f,1.7f },{ "Strong",0.9f,0.3f,2.0f }
};
static int fade = 2,glow = 1;
static volatile bool isAllowed = true,redraw = true,isNewLook = true;

//
//      A line that is being drawn : for each pixel along it, how far it moves across.
//
typedef struct {
    float along,across,slope;                                                       // Where it starts, in pixels, and across for each along
    int from,to;                                                                    // Pixels along
    int last;                                                                       // Its last band
    const uint8_t *taps;                                                            // For its slope, [PHASES][TAPS]
    uint16_t bright;
    bool isDown;                                                                    // Along is down the screen
    uint8_t colour;                                                                 // For glasses, which 4 bits it is in
} DRAWING;

#define MOST            (1024)                                                      // In a band at once
static uint8_t *band;                                                               // BAND_HEIGHT * BAND_WIDTH
static uint8_t taps[SLOPES][PHASES][TAPS];
static DRAWING *drawing;                                                            // Those in this band
static uint16_t first[LISTS][BANDS];                                                // Those that start in each
static uint64_t shown[BANDS];                                                       // The tiles that aren't black
static uint32_t colours[2][256];                                                    // White, or if any line isn't, a colour in the lowest two bits
static uint8_t mask = 0xFF;                                                         // Of the brightness, that is what is left of it
#define IN_COLOUR       (0xFC)                                                      // For the 3D Imager
#define FOR_GLASSES     (0xF0)                                                      // and for red and cyan ones

static void *_Allocate(int size) {
    #ifdef RUNTIME
    return calloc(1,size);
    #else
    return heap_caps_calloc(1,size,MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL);
    #endif
}

/**
 * @brief      How bright each pixel across a line is : near its middle, and the glow round that.
 */
static void _MakeLook(void) {
    const float width = glows[glow].width,much = glows[glow].glow,wide = glows[glow].far;
    for (int slope = 0;slope < SLOPES;slope++) {
        const float s = (slope + 0.5f) / SLOPES,part = 1.0f / sqrtf(1.0f + s * s);  // How far across it is, for each pixel up or down
        for (int phase = 0;phase < PHASES;phase++) for (int t = 0;t < TAPS;t++) {
            const float d = (t - BEFORE + 0.5f - (phase + 0.5f) / PHASES) * part;
            const float v = expf(-d * d / (2 * width * width)) * (1.0f - much) + expf(-d * d / (2 * wide * wide)) * much;
            const int level = v * 255.0f;
            taps[slope][phase][t] = (level < 6) ? 0 : level;
        }
    }
}

static void _MakeColours(void) {
    static const float tints[4][3] = { { 0.88f,0.95f,1.0f },{ 1.0f,0.15f,0.12f },{ 0.15f,1.0f,0.2f },{ 0.3f,0.4f,1.0f } };
    const bool isGlasses = IMGGetView() == IMG_VIEWS - 1;
    for (int i = 0;i < 512;i++) {
        const bool isColour = i >= 256;
        if (isColour && isGlasses) {                                                // Red, and cyan
            const uint32_t red = powf(((i >> 4) & 15) / 15.0f,0.8f) * 255.0f,cyan = powf((i & 15) / 15.0f,0.8f) * 255.0f;
            colours[1][i & 255] = cyan | (cyan << 8) | (red << 16);
            continue;
        }
        const float v = powf((isColour ? i & IN_COLOUR : i) / 255.0f,0.8f) * 255.0f; // (The display's own curve does the rest.)
        const float *t = tints[(!isColour || (i & 3) == 3) ? BEAM_WHITE : BEAM_RED + (i & 3)];
        colours[isColour][i & 255] = (uint32_t)(v * t[2]) | ((uint32_t)(v * t[1]) << 8) | ((uint32_t)(v * t[0]) << 16);
    }
}

// *******************************************************************************************
//
//                                          A band
//
// *******************************************************************************************

#define TILES_IN(from,to)   ((~0ULL << ((from) / TILE)) & (~0ULL >> (63 - (to) / TILE)))

/**
 * @brief      Light a pixel, for red and cyan glasses.
 *
 * @param[in]  which  0xF0 for red, 0x0F for cyan, or both
 */
static inline void _LightEye(uint8_t *p,uint32_t v,uint8_t which) {
    const uint8_t wanted = ((v & 0xF0) | (v >> 4)) & which;
    const uint8_t red = ((wanted & 0xF0) > (*p & 0xF0)) ? wanted & 0xF0 : *p & 0xF0;
    const uint8_t cyan = ((wanted & 0x0F) > (*p & 0x0F)) ? wanted & 0x0F : *p & 0x0F;
    *p = red | cyan;
}

/**
 * @brief      Draw a dot : it is round, and wider if it is bright.
 */
static uint64_t KEEPINRAM(_Dot)(const DRAWING *d,int top) {
    const float x = d->along,y = d->across - top;
    const int cx = x,cy = (int)(y + SPARE) - SPARE;
    if (cy < -3 || cy > TILE + 2 || cx < -4 || cx >= SCR_WIDTH + 4) return 0;       // (It isn't in this one.)
    const uint8_t *down = taps[0][(int)((y - cy) * PHASES) & (PHASES - 1)],*over = taps[0][(int)((x - cx) * PHASES) & (PHASES - 1)];
    for (int j = 0;j < TAPS;j++) {
        uint8_t *p = band + (cy + SPARE + j - BEFORE) * BAND_WIDTH + SPARE + cx - BEFORE;
        const uint32_t level = d->bright * down[j] * 5 / 4;
        for (int i = 0;i < TAPS;i++) {
            uint32_t v = (level * over[i]) >> 16;
            if (v > 255) v = 255;
            if (mask == FOR_GLASSES) { _LightEye(&p[i],v,d->colour);continue; }
            v = (v & mask) | d->colour;
            if (v > p[i]) p[i] = v;
        }
    }
    const int from = (cx - BEFORE < 0) ? 0 : cx - BEFORE,to = (cx + 3 >= SCR_WIDTH) ? SCR_WIDTH - 1 : cx + 3;
    return (from > to) ? 0 : TILES_IN(from,to);
}

/**
 * @brief      Draw the part of a line that is in this band. (It is compiled twice, as this is where most of the time goes.)
 *
 * @return     The tiles that it is in.
 */
static inline __attribute__((always_inline)) uint64_t _DrawLine(const DRAWING *d,int top,const bool isGlasses) {
    int from = d->from,to = d->to;
    if (from > to) return _Dot(d,top);
    if (d->isDown) {
        if (from < top) from = top;
        if (to > top + TILE - 1) to = top + TILE - 1;
        if (from > to) return 0;
    } else {                                                                        // Where is it near enough to the band ?
        const float low = top - 4.0f - d->across,high = top + TILE + 3.0f - d->across;
        if (fabsf(d->slope) > 0.002f) {
            float a = low / d->slope,b = high / d->slope;
            if (a > b) { const float c = a;a = b;b = c; }
            const int start = (int)(d->along + a),end = (int)(d->along + b) + 1;
            if (from < start) from = start;
            if (to > end) to = end;
            if (from > to) return 0;
        } else if (low > 0 || high < 0) return 0;
    }
    //
    //      Positions across are in 65536ths of a pixel, and are never less than 0 here.
    //
    const float at = d->across + (from + 0.5f - d->along) * d->slope + (d->isDown ? SPARE : SPARE - top);
    int32_t across = at * 65536.0f;
    const int32_t slope = d->slope * 65536.0f;
    const uint8_t *const table = d->taps;
    const uint32_t bright = d->bright,keep = mask,hue = d->colour;
    const int edge = (d->isDown ? BAND_WIDTH : BAND_HEIGHT) - TAPS + BEFORE;        // The last that all of its pixels fit in
    const int start = across >> 16;
    #define LIGHT(p,t)  if (isGlasses) _LightEye(&(p),(bright * w[t]) >> 8,hue); else { const uint32_t _v = (((bright * w[t]) >> 8) & keep) | hue;if (_v > (p)) (p) = _v; }
    if (d->isDown) {
        uint8_t *row = band + (from - top + SPARE) * BAND_WIDTH;
        for (int n = from;n <= to;n++,row += BAND_WIDTH,across += slope) {
            const int c = across >> 16;
            if (c < BEFORE || c > edge) continue;
            const uint8_t *w = table + ((across >> 12) & 15) * TAPS;
            uint8_t *p = row + c - BEFORE;
            LIGHT(p[0],0);LIGHT(p[1],1);LIGHT(p[2],2);LIGHT(p[3],3);LIGHT(p[4],4);LIGHT(p[5],5);
        }
        int x0 = (start < (across >> 16) ? start : across >> 16) - SPARE - BEFORE,x1 = (start > (across >> 16) ? start : across >> 16) - SPARE + 4;
        if (x0 < 0) x0 = 0;
        if (x1 >= SCR_WIDTH) x1 = SCR_WIDTH - 1;
        return (x0 > x1) ? 0 : TILES_IN(x0,x1);
    }
    for (int n = from;n <= to;n++,across += slope) {
        const int c = across >> 16;
        if (c < BEFORE || c > edge) continue;
        const uint8_t *w = table + ((across >> 12) & 15) * TAPS;
        uint8_t *p = band + (c - BEFORE) * BAND_WIDTH + SPARE + n;
        LIGHT(p[0],0);LIGHT(p[BAND_WIDTH],1);LIGHT(p[BAND_WIDTH * 2],2);LIGHT(p[BAND_WIDTH * 3],3);LIGHT(p[BAND_WIDTH * 4],4);LIGHT(p[BAND_WIDTH * 5],5);
    }
    return TILES_IN(from,to);
}

static uint64_t KEEPINRAM(_Line)(const DRAWING *d,int top) { return _DrawLine(d,top,false); }
static uint64_t _LineForGlasses(const DRAWING *d,int top) { return _DrawLine(d,top,true); }

/**
 * @brief      Get a line ready to be drawn.
 */
static void KEEPINRAM(_Prepare)(DRAWING *d,const BEAMLINE *l,int bright) {
    const float unit = 1.0f / BEAM_UNIT;
    float x0 = l->x0 * unit,y0 = l->y0 * unit,x1 = l->x1 * unit,y1 = l->y1 * unit;
    const float ax = fabsf(x1 - x0),ay = fabsf(y1 - y0);
    const float bottom = ((y0 > y1) ? y0 : y1) + 3.0f;
    d->last = (bottom < 0) ? 0 : (int)bottom / TILE;
    d->bright = bright;
    if (mask == FOR_GLASSES) d->colour = (l->colour == BEAM_WHITE) ? 0xFF : (l->colour == BEAM_RED) ? 0xF0 : 0x0F;
    else d->colour = (mask == 0xFF) ? 0 : (l->colour == BEAM_WHITE || l->colour == BEAM_CYAN) ? 3 : l->colour - BEAM_RED;
    if (ax < 0.5f && ay < 0.5f) { d->along = x0;d->across = y0;d->from = 1;d->to = 0;return; } // A dot
    d->isDown = ay > ax;
    if (d->isDown) { float t = x0;x0 = y0;y0 = t;t = x1;x1 = y1;y1 = t; }           // Now x is along.
    if (x0 > x1) { float t = x0;x0 = x1;x1 = t;t = y0;y0 = y1;y1 = t; }
    d->along = x0;d->across = y0;d->slope = (y1 - y0) / (x1 - x0);
    d->from = (x0 < 0) ? 0 : (int)x0;d->to = (x1 < 0) ? -1 : (int)x1;
    const int most = (d->isDown ? SCR_HEIGHT : SCR_WIDTH) - 1;
    if (d->to > most) d->to = most;
    if (d->from > d->to) { d->last = -1;return; }                                   // It is all off the edge.
    int slope = fabsf(d->slope) * SLOPES;
    d->taps = taps[(slope >= SLOPES) ? SLOPES - 1 : slope][0];
}

/**
 * @brief      Copy the tiles of a band that need it to the frame buffer.
 */
static void KEEPINRAM(_Show)(uint8_t *fb,int n,uint64_t lit,bool all) {
    const uint64_t wanted = all ? TILES_IN(0,SCR_WIDTH - 1) : lit | shown[n];
    shown[n] = lit;
    if (wanted == 0) return;
    const uint32_t *const table = colours[mask != 0xFF];
    for (int row = 0;row < TILE;row++) {
        const uint8_t *from = band + (row + SPARE) * BAND_WIDTH + SPARE;
        uint8_t *to = fb + (n * TILE + row) * DSP_STRIDE + LEFT * DSP_BYTES_PER_PIXEL;
        for (uint64_t left = wanted;left != 0;left &= left - 1) {
            const int tile = __builtin_ctzll(left);
            const uint8_t *p = from + tile * TILE;
            uint8_t *q = to + tile * TILE * DSP_BYTES_PER_PIXEL;
            const uint32_t *w = (const uint32_t *)p;
            if ((w[0] | w[1] | w[2] | w[3]) == 0) { memset(q,0,TILE * DSP_BYTES_PER_PIXEL);continue; }
            uint32_t *o = (uint32_t *)q;                                            // (Tiles start on words.)
            for (int i = 0;i < TILE;i += 4,p += 4,o += 3) {
                const uint32_t a = table[p[0]],b = table[p[1]],c = table[p[2]],d = table[p[3]];
                o[0] = a | (b << 24);o[1] = (b >> 8) | (c << 16);o[2] = (c >> 16) | (d << 8);
            }
        }
    }
    DSPFlush(n * TILE,TILE);
}

// *******************************************************************************************
//
//                                         A picture
//
// *******************************************************************************************

static volatile uint32_t drawingOf = 0;                                             // How many had been finished when it began

static void KEEPINRAM(_Draw)(uint32_t finished) {
    drawingOf = finished;
    const uint64_t began = COMClockMicroseconds();
    static bool isGlasses = false;                                                  // As the colours are
    const bool all = redraw;
    redraw = false;
    if (isNewLook) { isNewLook = false;_MakeLook();_MakeColours();isGlasses = IMGGetView() == IMG_VIEWS - 1; }
    mask = 0xFF;
    BEAMLINE *lines[LISTS];
    int bright[LISTS];
    for (int i = 0;i < LISTS;i++) {
        bright[i] = 0;
        memset(first[i],0xFF,sizeof(first[i]));
        if (finished < (uint32_t)i + 1) continue;
        const BEAMPICTURE *p = BEAMGet(finished - 1 - i);
        const bool isPart = BEAMGet(finished - 1)->isPart && i == 1;
        bright[i] = isPart ? fades[fade].part : fades[fade].whole[i];
        lines[i] = p->lines;
        if (bright[i] == 0) continue;
        for (int n = 0;n < p->count;n++) {
            BEAMLINE *l = &p->lines[n];
            if (l->colour != BEAM_WHITE) mask = isGlasses ? FOR_GLASSES : IN_COLOUR;
            int top = (((l->y0 < l->y1) ? l->y0 : l->y1) / BEAM_UNIT - 3) / TILE;
            if (top < 0) top = 0;
            if (top >= BANDS) continue;
            l->next = first[i][top];first[i][top] = n;
        }
    }
    int count = 0;
    uint8_t *fb = NULL;
    #ifdef RUNTIME
    fb = DSPGetFrameBuffer();
    #else
    static uint8_t *buffer = NULL;                                                  // (Asking for it waits for this task.)
    if (buffer == NULL) buffer = DSPGetFrameBuffer();
    fb = buffer;
    #endif
    for (int n = 0;n < BANDS;n++) {
        for (int i = 0;i < LISTS;i++) for (int next = first[i][n];next != NONE;next = lines[i][next].next) {
            if (count >= MOST) break;
            _Prepare(&drawing[count],&lines[i][next],(lines[i][next].brightness * bright[i]) >> 8);
            if (drawing[count].last >= n) count++;
        }
        uint64_t lit = 0;
        if (count > 0) memset(band,0,BAND_HEIGHT * BAND_WIDTH);
        for (int i = 0;i < count;) {
            lit |= (mask == FOR_GLASSES) ? _LineForGlasses(&drawing[i],n * TILE) : _Line(&drawing[i],n * TILE);
            if (drawing[i].last <= n) drawing[i] = drawing[--count]; else i++;
        }
        if (lit != 0 || shown[n] != 0 || all) {
            if (lit == 0) memset(band,0,BAND_HEIGHT * BAND_WIDTH);
            _Show(fb,n,lit,all);
        }
    }
    MCHSTATISTICS *s = MCHGetStatistics();
    s->drawn++;s->drawTime = COMClockMicroseconds() - began;
    if (s->drawTime > s->longestDraw) s->longestDraw = s->drawTime;
}

// *******************************************************************************************
//
//                                          The task
//
// *******************************************************************************************

#ifdef RUNTIME

static bool _TaskInitialise(void) { return true; }
void SCRNewPicture(void) { if (isAllowed) _Draw(BEAMFinished()); }
bool SCRReady(void) { return true; }
void SCRFlush(void) { }
void SCRRedraw(void) { redraw = true;_Draw(BEAMFinished()); }

#else

#define VIDEO_CORE      (1)
#define VIDEO_PRIORITY  (3)                                                         // Below the sound's and USB's

static uint32_t wanted = 0,done = 0;                                                // Counts of what has been asked for
static TaskHandle_t task = NULL;

#define GET(v)      __atomic_load_n(&(v),__ATOMIC_SEQ_CST)
#define SET(v,n)    __atomic_store_n(&(v),n,__ATOMIC_SEQ_CST)

static void KEEPINRAM(_Task)(void *arg) {
    while (true) {
        ulTaskNotifyTake(pdTRUE,portMAX_DELAY);                                     // (One given while it was drawing is still there.)
        while (done != GET(wanted)) {
            const uint32_t now = GET(wanted);
            _Draw(BEAMFinished());
            SET(done,now);
        }
    }
}

static void KEEPINRAM(_Ask)(void) { SET(wanted,wanted + 1);xTaskNotifyGive(task); }

void KEEPINRAM(SCRNewPicture)(void) { if (isAllowed) _Ask(); }
bool KEEPINRAM(SCRReady)(void) { return GET(done) == GET(wanted); }

void SCRFlush(void) {
    if (xTaskGetCurrentTaskHandle() == task) return;                                // (It is the drawing that wants it.)
    while (!SCRReady()) vTaskDelay(1);
}

void SCRRedraw(void) { redraw = true;_Ask(); }

static bool _TaskInitialise(void) {
    xTaskCreatePinnedToCore(_Task,"video",4096,NULL,VIDEO_PRIORITY,&task,VIDEO_CORE);
    DSPSetWait(SCRFlush);
    return task != NULL;
}

#endif

bool SCRInitialise(void) {
    band = _Allocate(BAND_HEIGHT * BAND_WIDTH);
    #ifdef RUNTIME
    drawing = calloc(MOST,sizeof(DRAWING));
    #else
    drawing = heap_caps_calloc(MOST,sizeof(DRAWING),MALLOC_CAP_8BIT | MALLOC_CAP_SPIRAM);
    #endif
    return band != NULL && drawing != NULL && _TaskInitialise();
}

/**
 * @brief      Is a list, which has the same place as this one, being drawn ? (On the PC they are drawn at once.)
 */
bool KEEPINRAM(SCRIsUsing)(uint32_t n) {
    if (SCRReady()) return false;
    for (int i = 1;i <= LISTS;i++) if (((n ^ (drawingOf - i)) & (BEAM_PICTURES - 1)) == 0) return true;
    return false;
}

void KEEPINRAM(SCRAllow)(bool on) { isAllowed = on; }

void SCRSetFade(int n) { fade = n; }
int SCRGetFade(void) { return fade; }
const char *SCRFadeName(int n) { return fades[n].name; }
void SCRNewColours(void) { isNewLook = true; }
void SCRSetGlow(int n) { glow = n;isNewLook = true; }
int SCRGetGlow(void) { return glow; }
const char *SCRGlowName(int n) { return glows[n].name; }
