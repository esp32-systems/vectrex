// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      input.c
//      Purpose :   Keys for the emulator itself, gamepads, the mouse, and starting cartridges
//      Date :      27th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Ctrl-Escape     Turn it off and on
//      Ctrl-F1         The reset button
//      Ctrl-F12        Turbo
//
//      A gamepad's buttons are 4 at the bottom, 3 at the right, 2 at the left and 1 at the top, as most games fire with 4 and use 3 next. Its left
//      stick goes everywhere that a real one does, and its pad all the way.
//
//      The mouse is the light pen.
//
//      -press is for tests : "60:4 70:- 100:r4/l1" holds player 1's button 4 from frame 60 to 70, then right and button 4 from frame
//      100, when player 2 has left and button 1. The letters are u r d l, and 1 to 4.
//

#include <stdlib.h>
#include <string.h>
#include "vectrex.h"
#include "vec_module.h"
#include "display_module.h"
#include "usb_keycodes.h"
#include "input.h"
#include "menu.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

#define CTRL            (0x11)                                                      // Either
#define DEAD            (12)                                                        // A stick this near its middle is there
#define FULL            (127)

static volatile bool powerWanted = false,resetWanted = false,turboWanted = false;
static const char *presses = NULL;                                                  // What is left of -press

static void _KeyChanged(uint8_t code,uint8_t modifiers,bool isDown) {               // (This is in the keyboard's task.)
    if (!isDown || MENKey(code)) return;
    #ifdef CPU_DEBUGGER
    DBGKeyPressed(code);
    #endif
    if (code == KEY_ESC && (modifiers & CTRL)) powerWanted = true;
    if (code == KEY_F1 && (modifiers & CTRL)) resetWanted = true;
    if (code == KEY_F12 && (modifiers & CTRL)) turboWanted = true;
}

void INPInitialise(void) { KBDSetKeyHandler(_KeyChanged); }

bool INPStartFile(const char *name) {
    if (!CARInsert(name)) return false;
    MCHPower();
    return true;
}

#define LETTERS         "urdl1234"

bool INPSetPresses(const char *text) {
    for (const char *p = text;*p != '\0';) {
        if (strtol(p,(char **)&p,10) < 0 || *p++ != ':') return false;
        p += strspn(p,LETTERS "/-");
        if (*p != '\0' && *p++ != ' ') return false;
    }
    presses = text;
    return true;
}

void INPFrame(uint32_t frame) {
    while (presses != NULL && *presses != '\0') {
        char *p;
        if (frame < strtoul(presses,&p,10)) return;
        int x[PAD_PLAYERS] = { 0 },y[PAD_PLAYERS] = { 0 },n = 0;
        uint32_t held[PAD_PLAYERS] = { 0 };
        for (p++;*p != '\0' && *p != ' ';p++) switch (*p) {
            case '/':   if (n < PAD_PLAYERS - 1) n++;break;
            case 'u':   y[n] = FULL;break;
            case 'd':   y[n] = -FULL;break;
            case 'l':   x[n] = -FULL;break;
            case 'r':   x[n] = FULL;break;
            case '1' ... '4': held[n] |= PAD_BUTTON(*p - '0');break;
        }
        for (int i = 0;i < PAD_PLAYERS;i++) PADHold(i,x[i],y[i],held[i]);
        presses = (*p == ' ') ? p + 1 : p;
    }
}

static int _Stick(int pad,int stick) {
    if (pad != 0) return pad * FULL;
    return (abs(stick) < DEAD) ? 0 : (stick < -FULL) ? -FULL : stick;
}

static void _Gamepad(int n) {
    static const struct { uint32_t button,is; } buttons[] = {
        { HIDPAD_A,PAD_BUTTON(4) },{ HIDPAD_B,PAD_BUTTON(3) },{ HIDPAD_X,PAD_BUTTON(2) },{ HIDPAD_Y,PAD_BUTTON(1) },
        { HIDPAD_RB,PAD_BUTTON(4) },{ HIDPAD_LB,PAD_BUTTON(1) }
    };
    const HIDGAMEPAD *p = HIDReadGamepad(n);
    if (p == NULL || !p->connected) { PADSetGamepad(n,0,0,0);return; }
    uint32_t held = 0;
    for (int i = 0;i < (int)(sizeof(buttons) / sizeof(buttons[0]));i++) if (p->buttons & buttons[i].button) held |= buttons[i].is;
    PADSetGamepad(n,_Stick(p->dx,p->lx),-_Stick(p->dy,p->ly),held);                 // (Down is more, for a gamepad.)
}

/**
 * @brief      The mouse is the light pen, which is on the glass while its left button is down.
 */
static void _Mouse(void) {
    static int x = SCR_WIDTH / 2,y = SCR_HEIGHT / 2,held = 0,lastX = 0,lastY = 0;
    int32_t movedX,movedY,buttons;
    int atX,atY;
    if (!HIDGetMouseMovement(&movedX,&movedY)) return;
    HIDGetMouseStatus(NULL,NULL,&buttons);
    buttons &= 1;
    if (movedX == lastX && movedY == lastY && buttons == held) return;              // (So that control.py's stays.)
    if (HIDGetPointer(&atX,&atY)) { x = atX - (DSP_WIDTH - SCR_WIDTH) / 2;y = atY; } // The PC's, on the display
    else { x += movedX - lastX;y += movedY - lastY; }
    x = (x < 0) ? 0 : (x >= SCR_WIDTH) ? SCR_WIDTH - 1 : x;
    y = (y < 0) ? 0 : (y >= SCR_HEIGHT) ? SCR_HEIGHT - 1 : y;
    lastX = movedX;lastY = movedY;held = buttons;
    BEAMPen(held != 0,x,y,MCHNow());
}

void INPUpdate(void) {
    for (int i = 0;i < PAD_PLAYERS;i++) _Gamepad(i);
    _Mouse();
    if (turboWanted) { turboWanted = false;MCHSetTurbo(!MCHGetTurbo()); }
    if (powerWanted) { powerWanted = false;MCHPower(); }
    if (resetWanted) { resetWanted = false;MCHReset(); }
}
