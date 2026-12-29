// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      main.c
//      Purpose :   Vectrex emulator
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Options, on the PC :
//
//          -start <file>       A cartridge (.vec, .bin, .gam, .rom, or a .zip with one in it) on the storage
//          -load <file>        One from the PC
//          -rom <n>            0 the American ROM, 1 the international
//          -fade <n>           0 none, 1 short, 2 usual, 3 long
//          -glow <n>           0 sharp, 1 slight, 2 strong
//          -imager <n>         What is seen of the 3-D games : 0 one eye, 1 both, 2 for red and cyan glasses
//          -pen <x>,<y>        Hold the light pen there, in pixels of the 576 x 720
//          -turbo              As fast as it can go
//          -speed <n>          Run at n times the speed, 1-16 ; 0 is flat out
//          -frames <n>         Run for n frames, of 30000 cycles, then close
//          -press <buttons>    Hold controllers' buttons from given frames : see input.c
//          -screenshot <file>  Save the display (a PPM file on the PC) when it closes
//          -dump <file>        Save the 64K that the processor sees when it closes
//          -lines <file>       Save the lines of the last picture, as text
//          -samples <file>     Save the sound : 16 bits, two channels, 48000Hz
//          -debug              Start stopped, in the debugger (Scroll Lock)
//

#include "vectrex.h"
#include "vec_module.h"
#include "control_module.h"
#include "network_module.h"
#include "roms_module.h"
#include "input.h"
#include "menu.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif
#include <string.h>
#include <strings.h>
#include <stdlib.h>

#define FLAT_OUT_US     (14000)
#define REPORT_FRAMES   (500)
#define MOST_LOADED     (2 * 1024 * 1024)

static int speed = -1;
static FILE *samples = NULL;                                                        // -samples
static uint32_t framesWanted = 0;
static const char *pictureFile = NULL,*dumpFile = NULL,*linesFile = NULL;
static const char *loadFile = NULL,*startFile = NULL;

static int penX = -1,penY = 0;                                                      // -pen

static void _Options(void) {
    for (int i = 0;i < COMArgumentCount();i++) {
        const char *option = COMArgument(i),*value = COMArgument(i + 1);
        #ifdef CPU_DEBUGGER
        if (strcmp(option,"-debug") == 0) DBGStartStopped();
        #endif
        if (strcmp(option,"-turbo") == 0) MCHSetTurbo(true);
        if (value == NULL) continue;
        if (strcmp(option,"-rom") == 0 && atoi(value) >= 0 && atoi(value) < MCH_ROMS) MCHChooseROM(atoi(value));
        if (strcmp(option,"-fade") == 0 && atoi(value) >= 0 && atoi(value) < SCR_FADES) SCRSetFade(atoi(value));
        if (strcmp(option,"-imager") == 0 && atoi(value) >= 0 && atoi(value) < IMG_VIEWS) IMGSetView(atoi(value));
        int x,y;
        if (strcmp(option,"-pen") == 0 && sscanf(value,"%d,%d",&x,&y) == 2 && x >= 0) { penX = x;penY = y; }
        if (strcmp(option,"-glow") == 0 && atoi(value) >= 0 && atoi(value) < SCR_GLOWS) SCRSetGlow(atoi(value));
        if (strcmp(option,"-speed") == 0) speed = atoi(value);
        if (strcmp(option,"-frames") == 0) framesWanted = atoi(value);
        if (strcmp(option,"-screenshot") == 0) pictureFile = value;
        if (strcmp(option,"-dump") == 0) dumpFile = value;
        if (strcmp(option,"-lines") == 0) linesFile = value;
        if (strcmp(option,"-press") == 0 && !INPSetPresses(value)) LOG("-press %s makes no sense",value);
        if (strcmp(option,"-load") == 0) loadFile = value;
        if (strcmp(option,"-start") == 0) startFile = value;
        if (strcmp(option,"-samples") == 0) samples = fopen(value,"wb");
    }
}

/**
 * @brief      -load : a cartridge from the PC.
 */
static bool _Load(void) {
    FILE *f = fopen(loadFile,"rb");
    uint8_t *data = (f == NULL) ? NULL : malloc(MOST_LOADED);
    const int size = (data == NULL) ? 0 : (int)fread(data,1,MOST_LOADED,f);
    if (f != NULL) fclose(f);
    if (size == 0) { free(data);LOG("%s can't be loaded",loadFile);return false; }
    const char *name = strrchr(loadFile,'/');
    char where[FS_MAXFILENAMESIZE+1];
    snprintf(where,sizeof(where),"%s",(name == NULL) ? loadFile : name + 1);        // No / : it isn't on the storage, so
    const bool ok = CARInsertData(where,data,size);                                 // the settings don't keep it.
    free(data);
    return ok;
}

static bool _SavePicture(void) {
    FILE *f = fopen(pictureFile,"wb");
    if (f == NULL) { LOG("Can't write %s",pictureFile);return false; }
    SCRRedraw();SCRFlush();
    fprintf(f,"P6\n%d %d\n255\n",DSP_WIDTH,DSP_HEIGHT);
    const uint8_t *p = DSPGetFrameBuffer();
    for (int i = 0;i < DSP_WIDTH * DSP_HEIGHT;i++,p += 3) { fputc(p[2],f);fputc(p[1],f);fputc(p[0],f); }
    return fclose(f) == 0;
}

static bool _SaveMemory(void) {
    FILE *f = fopen(dumpFile,"wb");
    if (f == NULL) { LOG("Can't write %s",dumpFile);return false; }
    for (int a = 0;a < 0x10000;a++) fputc(MCHPeek(a),f);
    return fclose(f) == 0;
}

/**
 * @brief      -lines : a line of text for each, with its ends in 16ths of a pixel, brightness and colour.
 */
static bool _SaveLines(void) {
    FILE *f = fopen(linesFile,"w");
    if (f == NULL) { LOG("Can't write %s",linesFile);return false; }
    const BEAMPICTURE *p = BEAMGet(BEAMFinished() - 1);
    for (int i = 0;i < p->count && BEAMFinished() > 0;i++) {
        const BEAMLINE *l = &p->lines[i];
        fprintf(f,"%d %d %d %d %d %d\n",l->x0,l->y0,l->x1,l->y1,l->brightness,l->colour);
    }
    return fclose(f) == 0;
}

static void _SaveSamples(void) {                                                    // -samples : a frame's
    static int16_t buffer[2 * 2048];
    for (int count = 1;count > 0;) { count = AUDTake(buffer,2048);fwrite(buffer,4,count,samples); }
}

static ROMFILE roms[] = { { MCH_ROM_FILE,MCH_ROM_SIZE,false,NULL },{ MCH_ROM_FILE2,MCH_ROM_SIZE,true,NULL },{ NULL,0,false,NULL } };

#ifdef CPU_DEBUGGER
static uint8_t *_Pointer(int cpu,uint16_t a) { return MCHPointer(a); }
static uint8_t *_Physical(uint32_t a) { return (a < (cartridge.hasBanks ? 0x10000 : 0x8000)) ? (uint8_t *)cartridge.data + a : NULL; }

static void _Describe(int line,char *buffer,int size) {
    int x,y;
    BEAMGetPosition(&x,&y);
    if (line == 0) snprintf(buffer,size,"BEAM \t%4d,%4d       \tT1    \t%04X  \tACR PCR \t%02X %02X  \tpicture \t%u",x,y,(MCHPeek(0xD005) << 8) | MCHPeek(0xD004),
                            via6522.acr,via6522.pcr,(unsigned)BEAMFinished());
    else snprintf(buffer,size,"PORTS\t %02X %02X          \tT2    \t%04X  \tIFR IER \t%02X %02X  \tstick   \t%d,%d",VIAGetPortOutputs(&via6522,VIA_PORT_A,via6522.last),
                  VIAGetPortOutputs(&via6522,VIA_PORT_B,via6522.last),(MCHPeek(0xD009) << 8) | MCHPeek(0xD008),via6522.ifr,via6522.ier,PADStick(0),PADStick(1));
}
static const DBGMACHINE debugged = { { &cpu6809,NULL },{ "6809",NULL },_Pointer,_Physical,_Describe,MCHExecute,MCHReset,CTLUpdate };
#endif

int MAINPROGRAM(void) {
    STGInitialise();
    DSPInitialise();
    HIDInitialise();
    SNDInitialise();
    NETInitialise();
    if (!MCHInitialise()) { LOG("Not enough memory");return 1; }
    const bool hasSound = AUDInitialise(SNDGetSampleFrequency());
    INPInitialise();
    CTLSetWaiting(true);                                                            // (Only its files and the display, until its ROM is there)
    if (!ROMLoad(MCH_NAME,roms,CTLUpdate)) return 1;
    CTLSetWaiting(false);
    for (int i = 0;i < MCH_ROMS;i++) { MCHSetROM(i,roms[i].data);ROMFree(&roms[i]); }
    #ifdef CPU_DEBUGGER
    DBGSetMachine(&debugged);
    #endif
    SETSetVolume(SETGetVolume());
    SETLoad();
    _Options();
    if (hasSound && samples == NULL) SNDSetSource(AUDFill);
    if (loadFile != NULL && !_Load()) { LOG("%s can't be used : %s",loadFile,CARProblem());return 1; }
    if (startFile != NULL && !CARInsert(startFile)) { LOG("%s can't be started : %s",startFile,CARProblem());if (framesWanted != 0) return 1; }
    MCHPower();
    if (penX >= 0) BEAMPen(true,penX,penY,MCHNow());
    if (speed >= 0) MCHSetSpeed(speed);
    LOG("Vectrex started");
    MCHSTATISTICS *s = MCHGetStatistics(),last = *s;
    while (COMAppRunning()) {
        const uint64_t from = COMClockMicroseconds();
        bool enough = false;
        CTLUpdate();
        if (CTLHasNewCartridge()) MENClose();
        if (MENUpdate()) { COMUpdate();continue; }
        INPUpdate();
        while (MCHUpdate()) {
            INPFrame(s->frames);
            if (samples != NULL) _SaveSamples();
            enough = framesWanted != 0 && s->frames >= framesWanted;
            if (s->frames % REPORT_FRAMES == 0 && framesWanted == 0) {
                LOG("%d%% busy, %d of %d pictures drawn, %dus for one (%d at most), %d lines, %dus out of step",
                    (int)((s->busy - last.busy) * 100 / ((uint64_t)REPORT_FRAMES * MCH_FRAME_US)),
                    (int)(s->drawn - last.drawn),(int)(s->pictures - last.pictures),(int)s->drawTime,(int)s->longestDraw,(int)s->lines,s->outOfStep);
                s->longestDraw = 0;
                last = *s;
            }
            if (enough || (MCHGetSpeed() != 0 && !MCHGetTurbo()) || COMClockMicroseconds() - from >= FLAT_OUT_US) break;
        }
        if (enough) break;
        COMUpdate();
    }
    if (samples != NULL) fclose(samples);
    if (pictureFile != NULL && !_SavePicture()) return 1;
    if (dumpFile != NULL && !_SaveMemory()) return 1;
    if (linesFile != NULL && !_SaveLines()) return 1;
    return 0;
}
