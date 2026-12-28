// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      vec_module.h
//      Purpose :   The Vectrex, interface
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#ifndef RUNTIME
#include "sdkconfig.h"
#endif
#include <stdint.h>
#include <stdbool.h>
#include "cpu_module.h"
#include "via_module.h"

#define MCH_NAME        "vectrex"                                                   // Its directories on the storage
#define MCH_MAX_SPEED   (16)
#define MCH_CLOCK       (1500000)                                                   // The 6809's, and what all times here are in
#define MCH_FRAME       (30000)                                                     // It has no frames : this is how long most pictures are
#define MCH_FRAME_US    (20000)
#define MCH_ROM_SIZE    (0x2000)
#define MCH_ROM_FILE    "exec_rom.bin"
#define MCH_ROM_FILE2   "exec_rom_intl_284001-1.bin"
#define MCH_ROMS        (2)

#define PAD_PLAYERS     (2)
#define PAD_BUTTONS     (4)

typedef struct {
    uint64_t cycles,busy;                                                           // The 6809's, and microseconds
    uint32_t frames,drawn;                                                          // Of 30000 cycles, and pictures drawn
    uint32_t pictures,lines;                                                        // Finished by the machine, and the lines in the last
    uint32_t drawTime,longestDraw;                                                  // Microseconds for the last, and the longest
    int outOfStep;                                                                  // With the display, microseconds. -1 : not kept
} MCHSTATISTICS;

//      vec_machine.c
extern CPU6809STATE cpu6809;
extern VIA via6522;
bool MCHInitialise(void);                                                           // false if there isn't enough memory
void MCHSetROM(int which,const uint8_t *rom);                                       // 0 American, 1 international. It is copied. NULL : none
void MCHChooseROM(int which);                                                       // Used when it is next reset
int MCHGetROM(void);
const char *MCHROMName(int which);
void MCHPower(void);                                                                // Turn it off, and on
void MCHReset(void);                                                                // The reset button : memory is kept
void MCHRunFrame(bool draw);
int64_t MCHNow(void);                                                               // Cycles since it was made, at the access being made now
int MCHExecute(int cycles);                                                         // For the debugger
void MCHBreakRun(void);                                                             // Interrupts or the like have changed : look again
uint8_t MCHPeek(uint16_t address);                                                  // As the 6809 sees it, with no effects
void MCHPoke(uint16_t address,uint8_t data);                                        // RAM, or the cartridge
uint8_t *MCHPointer(uint16_t address);                                              // NULL : it isn't memory
void MCHBank(void);                                                                 // The cartridge has changed, or its bank
int MCHGetSoundRegister(int n);                                                     // The AY-3-8912's, as they are now
//      vec_beam.c
#define BEAM_LINES      (6000)                                                      // The most in a picture
#define BEAM_PICTURES   (8)                                                         // Kept, a power of 2
#define BEAM_UNIT       (16)                                                        // Of a pixel
//
//      A line, with its ends in 16ths of the picture's pixels, from the top left. One that begins and ends in the same place is a dot.
//
typedef struct {
    int16_t x0,y0,x1,y1;
    uint8_t brightness,colour;                                                      // colour is BEAM_xxx
    uint16_t next;                                                                  // For the drawing
} BEAMLINE;
typedef struct {
    int count;
    bool isPart;                                                                    // It was cut off by time, so the last is as much of it
    BEAMLINE *lines;
} BEAMPICTURE;
enum { BEAM_WHITE,BEAM_RED,BEAM_GREEN,BEAM_BLUE,BEAM_CYAN,BEAM_NOTHING };           // White but for the 3D Imager. Nothing isn't drawn
bool BEAMInitialise(void);
void BEAMReset(int64_t now);
void BEAMMove(int64_t now,bool isRamp);                                             // The integrators run, or hold
void BEAMZero(int64_t now,bool isZero);                                             // They are held at 0
void BEAMX(int64_t now,int dac);                                                    // -128 to 127
void BEAMY(int64_t now,int dac);
void BEAMOffset(int64_t now,int dac);
void BEAMBrightness(int64_t now,int dac);
void BEAMLight(int64_t now,bool isLit);                                             // At once : the others take a while
void BEAMRun(int64_t now);                                                          // As far as this
void BEAMNewPicture(int64_t now);                                                   // The program has begun one
void BEAMSetColour(int colour);                                                     // Of what is drawn from now
uint32_t BEAMFinished(void);                                                        // How many pictures ever
const BEAMPICTURE *BEAMGet(uint32_t n);                                             // Of those, one of the last few
void BEAMPen(bool on,int x,int y,int64_t now);                                      // The light pen is there, in pixels, on the glass or not. x < 0 leaves it
bool BEAMIsPen(void);                                                               // It is on the glass
void BEAMGetPosition(int *x,int *y);                                                // Now, in pixels
//      vec_screen.c
#define SCR_WIDTH       (576)                                                       // Of the display
#define SCR_HEIGHT      (720)
#define SCR_FADES       (4)
#define SCR_GLOWS       (3)
bool SCRInitialise(void);
void SCRNewPicture(void);                                                           // One has been finished : draw it, if it isn't still drawing
void SCRAllow(bool on);                                                             // false : the machine is late, or hidden, so don't
bool SCRReady(void);                                                                // It isn't drawing
bool SCRIsUsing(uint32_t n);                                                        // It is drawing the list that would have this one's place
void SCRFlush(void);                                                                // Wait until it isn't
void SCRRedraw(void);                                                               // All of it, now
void SCRNewColours(void);                                                           // The Imager's view has changed
void SCRSetFade(int fade);
int SCRGetFade(void);
const char *SCRFadeName(int fade);
void SCRSetGlow(int glow);
int SCRGetGlow(void);
const char *SCRGlowName(int glow);
//      vec_cartridge.c
#define CAR_RAM         (0x2000)
#define CAR_RAM_SIZE    (0x800)
typedef struct {
    bool isIn;
    const uint8_t *data;                                                            // 32K, or 64K
    int size;                                                                       // Of its file
    bool hasBanks;                                                                  // 64K : PB6 chooses which half
    uint32_t check;                                                                 // CRC-32 of its file
    bool hasRAM;                                                                    // CAR_RAM_SIZE of it at CAR_RAM
    bool isMineStorm3D;                                                             // Its Imager had another wheel
} CARTRIDGE;
extern CARTRIDGE cartridge;
bool CARInitialise(void);
bool CARInsert(const char *name);                                                   // On the storage, or "" for none. Then turn it off and on
bool CARInsertData(const char *name,const uint8_t *data,int size);
const char *CARWhere(void);                                                         // Its name, or ""
const char *CARProblem(void);                                                       // Why it couldn't be
//      vec_imager.c
#define IMG_VIEWS       (3)                                                         // One eye, both, or for red and cyan glasses
#define IMG_NEVER       (0x7FFFFFFF)
void IMGReset(int64_t now);
void IMGRun(int64_t now);                                                           // Turn the wheel as far as this
void IMGMotor(int64_t now,bool drives);
int IMGNext(void);                                                                  // Cycles until it changes something, or IMG_NEVER
bool IMGIsHole(void);                                                               // The hole is there now
bool IMGIsTurning(void);
int IMGSpeed(void);                                                                 // Turns in 100 seconds
void IMGSetView(int view);
int IMGGetView(void);
const char *IMGViewName(int view);
//      vec_run.c
bool MCHUpdate(void);                                                               // Run a frame, if it is time for one
void MCHSetSpeed(int times);                                                        // 0 is flat out
int MCHGetSpeed(void);
void MCHSetTurbo(int on);                                                           // As fast as it can go, until it is turned off
int MCHGetTurbo(void);
void MCHPause(bool on);
bool MCHIsPaused(void);
void MCHRunFrames(uint32_t frames);                                                 // Then pause
uint32_t MCHFramesLeft(void);
void MCHDrawNextFrame(void);
MCHSTATISTICS *MCHGetStatistics(void);
//      vec_sound.c
bool AUDInitialise(int sampleRate);
void AUDReset(int64_t now);
void AUDWrite(int reg,uint8_t data,int64_t now);                                    // The AY-3-8912's
void AUDLevel(int dac,int64_t now);                                                 // Straight from the DAC, -128 to 127
void AUDAdvance(int64_t now);                                                       // It can go as far as this
void AUDFill(int16_t *stereo,int frames);
int AUDTake(int16_t *stereo,int most);                                              // All there is, for -samples : not with AUDFill
//      vec_pads.c
#define PAD_LAYOUTS     (3)
#define PAD_BUTTON(n)   (1 << ((n) - 1))                                            // 1 to 4, as they are marked
void PADReset(void);
void PADUpdate(void);                                                               // Once a frame
uint8_t PADButtons(void);                                                           // As the AY-3-8912 reads them : 0 is pressed
int PADStick(int n);                                                                // 0 player 1 across, 1 up, 2 and 3 player 2. -128 to 127, right and up
void PADSetGamepad(int n,int x,int y,uint32_t buttons);                             // From a gamepad
void PADHold(int n,int x,int y,uint32_t buttons);                                   // From control.py, and -press
void PADSetKeys(int layout);                                                        // Whose the keys are
int PADGetKeys(void);
const char *PADKeysName(int layout);
