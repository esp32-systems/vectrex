// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      gamepad.c
//      Purpose :   Check what gamepads and the mouse do (input.c), without having any
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      input.c is included here, and what it calls is below. "make -C source/tests/vectrex" runs it.
//

#include <stdio.h>
#include "../../vectrex/input.c"

CARTRIDGE cartridge;
static HIDGAMEPAD pad = { .connected = true };
static MCHSTATISTICS statistics;
static uint32_t held[PAD_PLAYERS];
static int x[PAD_PLAYERS],y[PAD_PLAYERS],which = 0;

HIDGAMEPAD *HIDReadGamepad(uint32_t n) { return (int)n == which ? &pad : NULL; }
void PADSetGamepad(int n,int dx,int dy,uint32_t buttons) { x[n] = dx;y[n] = dy;held[n] = buttons; }
void PADHold(int n,int dx,int dy,uint32_t buttons) { }
MCHSTATISTICS *MCHGetStatistics(void) { return &statistics; }
static int penX = 0,penY = 0,moved = 0,left = 0,penIs = 0;
void BEAMPen(bool on,int px,int py,int64_t now) { penIs = on;penX = px;penY = py; }
int64_t MCHNow(void) { return 0; }
bool HIDGetMouseMovement(int32_t *px,int32_t *py) { *px = moved;*py = -moved;return true; }
void HIDGetMouseStatus(int32_t *px,int32_t *py,int32_t *b) { *b = left; }
bool HIDGetPointer(int *px,int *py) { return false; }
void MCHPower(void) { }
void MCHReset(void) { }
void MCHSetTurbo(int on) { }
int MCHGetTurbo(void) { return 0; }
bool MENKey(uint8_t code) { return false; }
void KBDSetKeyHandler(KBDKEYHANDLER handler) { }
bool CARInsert(const char *name) { return true; }

static int wrong = 0;
static void _Check(const char *name,int is,int should) { if (is != should) { wrong++;printf("%s : %d, and it should be %d\n",name,is,should); } }
static void _Hold(uint32_t buttons,int dx,int dy,int lx,int ly) { pad.buttons = buttons;pad.dx = dx;pad.dy = dy;pad.lx = lx;pad.ly = ly;statistics.frames++;INPUpdate(); }

int main(void) {
    static const struct { uint32_t button;int is; } buttons[] = { { HIDPAD_A,4 },{ HIDPAD_B,3 },{ HIDPAD_X,2 },{ HIDPAD_Y,1 },{ HIDPAD_RB,4 },{ HIDPAD_LB,1 } };
    for (which = 0;which < PAD_PLAYERS;which++) {
        for (int i = 0;i < 6;i++) { _Hold(buttons[i].button,0,0,0,0);_Check("A button",held[which],PAD_BUTTON(buttons[i].is)); }
        _Hold(0,1,-1,0,0);_Check("The pad, right",x[which],127);_Check("and up",y[which],127);
        _Hold(0,-1,1,0,0);_Check("The pad, left",x[which],-127);_Check("and down",y[which],-127);
        _Hold(0,0,0,50,-90);_Check("The stick goes anywhere",x[which],50);_Check("and up is more",y[which],90);
        _Hold(0,0,0,-128,-128);_Check("as far as the left",x[which],-127);_Check("and the top",y[which],127);
        _Hold(0,0,0,8,-8);_Check("Near the middle is the middle",x[which] | y[which],0);
        _Check("The other has nothing",x[!which] | y[!which] | (int)held[!which],0);
    }
    moved = 50;INPUpdate();_Check("The mouse moves the pen",penX * 1000 + penY,338310);_Check("which isn't on the glass",penIs,0);
    left = 1;moved = 900;INPUpdate();_Check("It stops at the edges",penX * 1000 + penY,575000);_Check("and its button puts it there",penIs,1);
    printf(wrong == 0 ? "The gamepads and mouse are right\n" : "%d are wrong\n",wrong);
    return wrong != 0;
}
