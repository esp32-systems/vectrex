// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      vec_pads.c
//      Purpose :   The two controllers
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Each has a stick, which can be anywhere, and four buttons in a row, 1 to 4. The buttons are on the AY-3-8912's port : bits 0 to 3 the
//      first's, 4 to 7 the second's, and 0 is pressed. The sticks are voltages, that a program compares with the DAC's (vec_machine.c).
//
//      A key moves a stick all the way.
//

#include "common_module.h"
#include "keyboard_module.h"
#include "usb_keycodes.h"
#include "vec_module.h"

#define FULL            (127)

typedef struct { uint8_t left,right,up,down,buttons[PAD_BUTTONS],other4; } KEYS;    // other4 is another for button 4, or 0

static const KEYS arrows = { KEY_LEFT,KEY_RIGHT,KEY_UP,KEY_DOWN,{ KEY_Z,KEY_X,KEY_C,KEY_V },KEY_SPACE };
static const KEYS letters = { KEY_A,KEY_D,KEY_W,KEY_S,{ KEY_G,KEY_H,KEY_J,KEY_K },0 };
static const struct { const char *name;const KEYS *keys[PAD_PLAYERS]; } layouts[PAD_LAYOUTS] = {
    { "Arrows 1, WASD 2",{ &arrows,&letters } },
    { "WASD 1, arrows 2",{ &letters,&arrows } },
    { "Not used",{ NULL,NULL } }
};

typedef struct { int x,y;uint32_t buttons; } PAD;

static int layout = 0;
static PAD pads[PAD_PLAYERS],held[PAD_PLAYERS];                                     // Gamepads, and control.py's
static int sticks[PAD_PLAYERS * 2];                                                 // As they are now
static uint8_t buttonsNow = 0xFF;

void PADSetGamepad(int n,int x,int y,uint32_t b) { pads[n] = (PAD){ x,y,b }; }
void PADHold(int n,int x,int y,uint32_t b) { held[n] = (PAD){ x,y,b }; }
void PADSetKeys(int n) { layout = n; }
int PADGetKeys(void) { return layout; }
const char *PADKeysName(int n) { return layouts[n].name; }
uint8_t KEEPINRAM(PADButtons)(void) { return buttonsNow; }
int KEEPINRAM(PADStick)(int n) { return sticks[n]; }

static int _Limit(int v) { return (v > FULL) ? FULL : (v < -FULL - 1) ? -FULL - 1 : v; }

void PADUpdate(void) {
    const bool isCommand = KBDIsUSBKeyDown(KEY_LEFTCTRL) || KBDIsUSBKeyDown(KEY_RIGHTCTRL); // (Ctrl-F1 and others are the emulator's.)
    uint8_t all = 0;
    for (int n = 0;n < PAD_PLAYERS;n++) {
        int x = pads[n].x + held[n].x,y = pads[n].y + held[n].y;
        uint32_t b = pads[n].buttons | held[n].buttons;
        const KEYS *k = isCommand ? NULL : layouts[layout].keys[n];
        if (k != NULL) {
            if (KBDIsUSBKeyDown(k->left)) x -= FULL;
            if (KBDIsUSBKeyDown(k->right)) x += FULL;
            if (KBDIsUSBKeyDown(k->up)) y += FULL;
            if (KBDIsUSBKeyDown(k->down)) y -= FULL;
            for (int i = 0;i < PAD_BUTTONS;i++) if (KBDIsUSBKeyDown(k->buttons[i])) b |= 1 << i;
            if (k->other4 != 0 && KBDIsUSBKeyDown(k->other4)) b |= PAD_BUTTON(4);
        }
        sticks[n * 2] = _Limit(x);sticks[n * 2 + 1] = _Limit(y);
        all |= (b & 15) << (n * PAD_BUTTONS);
    }
    buttonsNow = ~all;
}

void PADReset(void) { buttonsNow = 0xFF;for (int i = 0;i < PAD_PLAYERS * 2;i++) sticks[i] = 0; }
