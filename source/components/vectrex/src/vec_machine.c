// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      vec_machine.c
//      Purpose :   The Vectrex : memory, the 6522's pins, reset, and running it
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Memory :    $0000-$7FFF     The cartridge. One of 64K has two halves, and PB6 says which is there
//                  $8000-$C7FF     Nothing
//                  $C800-$CFFF     RAM : 1K, twice
//                  $D000-$D7FF     The 6522, 128 times
//                  $D800-$DFFF     The RAM and the 6522 at once
//                  $E000-$FFFF     The ROM : Mine Storm, then the system's routines from $F000
//
//      Everything else is on the 6522's pins :
//
//          Port A      The DAC's input, and the AY-3-8912's data. The DAC is always joined to the beam's X
//          PB0         0 joins the DAC to what PB1 and PB2 choose as well : 0 the beam's Y, 1 the offset of both, 2 brightness, 3 the loudspeaker
//          PB1,PB2     These choose the joystick too : player 1's X and Y, then player 2's
//          PB3,PB4     The AY-3-8912's BC1 and BDIR : 3 its register's number is on port A, 2 writes it, 1 reads it
//          PB5         1 if the joystick chosen is more than the DAC. Programs find where it is by trying
//          PB6         The cartridge's
//          PB7         0 moves the beam. Timer 1 usually does it, for as long as the line's scale
//          CA1         The second player's button 4, which is the AY-3-8912's port's bit 7 as well
//          CA2         0 puts the beam in the middle
//          CB2         0 turns it off. The shift register usually does it, so its 8 bits are a pattern : text, or a dotted line
//
//      The 6522's interrupt is the 6809's IRQ, and the first player's button 4 its FIRQ. Few programs use either.
//
//      The 6809 runs until something happens that it should know of, which is only the 6522's interrupt. When it uses the 6522, _Follow() first
//      moves everything on to that cycle : timer 1 and the shift register change the beam by themselves, and the 6522 says when.
//

#include <stdlib.h>
#include <string.h>
#include "common_module.h"
#include "vec_module.h"
#include "ay8912_module.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define PAGE_BITS       (10)                                                        // The memory map is in 1Ks
#define PAGE_SIZE       (1 << PAGE_BITS)
#define PAGES           (0x10000 >> PAGE_BITS)
#define RAM_SIZE        (0x400)
#define NOTHING_THERE   (0x01)                                                      // What nothing reads as. See limits.md
#define IS_VIA(a)       (((a) & 0xF000) == 0xD000)
#define PEN_CYCLES      (50)
#define CARTRIDGE_BANK  (0x8000)

#define PB_DISABLED     (0x01)
#define PB_CHOICE(b)    (((b) >> 1) & 3)
#define PB_SOUND(b)     (((b) >> 3) & 3)                                            // SOUND_xxx
#define PB_COMPARE      (0x20)
#define PB_BANK         (0x40)
#define PB_STILL        (0x80)
enum { SOUND_IDLE,SOUND_READ,SOUND_WRITE,SOUND_CHOOSE };
enum { TO_Y,TO_OFFSET,TO_BRIGHTNESS,TO_SPEAKER };

CPU6809STATE cpu6809;
VIA via6522;
static uint8_t *readPage[PAGES],*writePage[PAGES];
static uint8_t *ram,*rom,*nothing,*lost;                                            // lost is what is written to ROM, or to nothing
static uint8_t *roms[MCH_ROMS];
static int romChosen = 0;
static bool isOn = false;
static int64_t ranFrom = 0;                                                         // When this call of the 6809 began,
static int asked = 0;                                                               // and what it was asked for
static bool isRunning = false;
static int64_t clockNow = 0;                                                        // When it isn't
static struct { uint8_t a,b;bool isZero,isLit; } pins;                              // As they were last seen
static uint8_t aySelected = 0,ayRegisters[16];

int64_t KEEPINRAM(MCHNow)(void) { return isRunning ? ranFrom + asked - cpu6809.remaining : clockNow; }
void KEEPINRAM(MCHBreakRun)(void) { if (isRunning) CPUBreak(&cpu6809); }
int MCHGetSoundRegister(int n) { return ayRegisters[n & 15]; }

// *******************************************************************************************
//
//                                      The 6522's pins
//
// *******************************************************************************************

/**
 * @brief      The AY-3-8912 does what BC1 and BDIR say with port A.
 */
static void KEEPINRAM(_Sound)(int what,uint8_t data,int64_t now) {
    if (what == SOUND_CHOOSE) aySelected = data & 15;
    if (what == SOUND_WRITE) {
        ayRegisters[aySelected] = data & AYMask(aySelected);
        if (aySelected < 14) AUDWrite(aySelected,data,now);
        if (aySelected == 7 || aySelected == 14) IMGMotor(now,(via6522.ier & 2) && (ayRegisters[7] & 0x40) && !(ayRegisters[14] & 0x40));
    }
    uint8_t drives = 0xFF;                                                          // What it puts on port A
    if (what == SOUND_READ) drives = (aySelected == 14 && !(ayRegisters[7] & 0x40)) ? PADButtons() & (IMGIsHole() ? 0x7F : 0xFF) : ayRegisters[aySelected];
    VIASetPortInputs(&via6522,VIA_PORT_A,drives,now);
}

/**
 * @brief      See what has changed on the pins, and tell the beam and the sound.
 */
static void KEEPINRAM(_Pins)(int64_t now) {
    const uint8_t b = VIAGetPortOutputs(&via6522,VIA_PORT_B,now);
    if (PB_SOUND(b) != SOUND_IDLE || PB_SOUND(pins.b) != SOUND_IDLE) {
        const uint8_t onA = VIAGetPortOutputs(&via6522,VIA_PORT_A,now);
        if (PB_SOUND(b) != PB_SOUND(pins.b) || onA != pins.a) _Sound(PB_SOUND(b),onA,now);
    }
    const uint8_t a = VIAGetPortOutputs(&via6522,VIA_PORT_A,now);
    const bool isLit = VIAGetControlLine(&via6522,VIA_CB2,now);
    const bool isZero = !VIAGetControlLine(&via6522,VIA_CA2,now);
    if (isLit != pins.isLit) BEAMLight(now,isLit);
    if (isZero != pins.isZero) BEAMZero(now,isZero);
    if (a != pins.a) BEAMX(now,(int8_t)a);
    if (!(b & PB_DISABLED) && (a != pins.a || ((b ^ pins.b) & 7) != 0)) switch (PB_CHOICE(b)) {
        case TO_Y:          BEAMY(now,(int8_t)a);break;
        case TO_OFFSET:     BEAMOffset(now,(int8_t)a);break;
        case TO_BRIGHTNESS: BEAMBrightness(now,(int8_t)a);break;
        case TO_SPEAKER:    AUDLevel((int8_t)a,now);break;
    }
    if ((b ^ pins.b) & PB_STILL) BEAMMove(now,!(b & PB_STILL));
    const bool isNewBank = ((b ^ pins.b) & PB_BANK) != 0;
    pins.a = a;pins.b = b;pins.isLit = isLit;pins.isZero = isZero;
    if (isNewBank && cartridge.hasBanks) MCHBank();
}

/**
 * @brief      Move on to a time, with all that timer 1 and the shift register do before then.
 */
static void KEEPINRAM(_Follow)(int64_t now) {
    while (true) {
        const int64_t from = via6522.last;
        const uint32_t next = VIACyclesToOutput(&via6522,from);
        if (next > now - from) break;
        _Pins(from + next);
    }
}

// *******************************************************************************************
//
//                                      The 6809 and memory
//
// *******************************************************************************************

static uint8_t KEEPINRAM(_ReadVIA)(uint16_t address) {
    const int64_t now = MCHNow();
    const int reg = address & 15;
    _Follow(now);
    if (reg == VIA_ORB) {
        const uint8_t in = (PADStick(PB_CHOICE(pins.b)) > (int8_t)pins.a) ? 0xFF : (uint8_t)~PB_COMPARE;
        VIASetPortInputs(&via6522,VIA_PORT_B,in,now);
    }
    if ((reg == VIA_ORA || reg == VIA_ORA_NH) && PB_SOUND(pins.b) == SOUND_READ) _Sound(SOUND_READ,0,now);
    if (reg == VIA_IFR && BEAMIsPen()) BEAMRun(now);                                // (It may have been seen since.)
    const uint8_t data = VIARead(&via6522,reg,now);
    if (reg == VIA_SR || reg == VIA_ORA || reg == VIA_ORB) { _Pins(now);MCHBreakRun(); } // (Only the shift register's matters to the beam.)
    else if (via6522.ier & 0x7F) MCHBreakRun();
    return data;
}

static void KEEPINRAM(_WriteVIA)(uint16_t address,uint8_t data) {
    const int64_t now = MCHNow();
    const int reg = address & 15;
    _Follow(now);
    VIAWrite(&via6522,reg,data,now);
    if (reg == VIA_T2CH) BEAMNewPicture(now);
    _Pins(now);
    if (via6522.ier & 0x7F) MCHBreakRun();
}

#define CPU_FETCH(cpu,address)      (readPage[(uint16_t)(address) >> PAGE_BITS][(address) & (PAGE_SIZE - 1)])
#define CPU_READ(cpu,address)       (IS_VIA(address) ? _ReadVIA(address) : CPU_FETCH(cpu,address))
#define CPU_WRITE(cpu,address,data) { if (IS_VIA(address)) _WriteVIA(address,data); \
                                      writePage[(uint16_t)(address) >> PAGE_BITS][(address) & (PAGE_SIZE - 1)] = (data); }
#define CPU_EACH_BYTE                                                               // The 6522 is to know when each is
#include "cpu_execute.h"

/**
 * @brief      The 6809, for some cycles or a few more. It stops sooner for an interrupt.
 */
int KEEPINRAM(MCHExecute)(int cycles) {
    if (IMGNext() != IMG_NEVER || BEAMIsPen()) _Follow(clockNow);                       // (They move the beam on, so all before then has to have been done.)
    IMGRun(clockNow);
    VIASetControlLine(&via6522,VIA_CA1,(PADButtons() & 0x80) && !IMGIsHole(),clockNow);
    const int turns = IMGNext();
    if (turns < cycles) cycles = turns;
    if (BEAMIsPen()) {                                                              // (Its interrupt is this late at most.)
        BEAMRun(clockNow);
        if (cycles > PEN_CYCLES) cycles = PEN_CYCLES;
    }
    const uint32_t next = VIACyclesToInterrupt(&via6522,clockNow);
    CPUSetIRQ(&cpu6809,next == 0);
    if (next != 0 && next < (uint32_t)cycles) cycles = next;
    ranFrom = clockNow;asked = cycles;cpu6809.remaining = cycles;
    isRunning = true;
    const int ran = CPUExecute(&cpu6809,cycles);
    isRunning = false;
    clockNow += ran;
    return ran;
}

static uint8_t *_Allocate(int size) {
    #ifdef RUNTIME
    return calloc(1,size);
    #else
    return heap_caps_calloc(1,size,MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL);
    #endif
}

static void _Map(int from,int to,const uint8_t *data) {
    for (int a = from;a < to;a += PAGE_SIZE) readPage[a >> PAGE_BITS] = (uint8_t *)data + a - from;
}

void MCHBank(void) {
    _Map(0,CARTRIDGE_BANK,cartridge.data + ((cartridge.hasBanks && (pins.b & PB_BANK)) ? CARTRIDGE_BANK : 0));
    for (int a = CAR_RAM;a < CAR_RAM + CAR_RAM_SIZE;a += PAGE_SIZE) writePage[a >> PAGE_BITS] = cartridge.hasRAM ? readPage[a >> PAGE_BITS] : lost;
}

uint8_t *MCHPointer(uint16_t a) { return (IS_VIA(a) || readPage[a >> PAGE_BITS] == nothing) ? NULL : &CPU_FETCH(NULL,a); }

uint8_t MCHPeek(uint16_t a) {
    const uint8_t *p = MCHPointer(a);
    if (p != NULL) return *p;
    if (!IS_VIA(a)) return NOTHING_THERE;
    VIA copy = via6522;                                                             // (Reading some of them changes them.)
    return VIARead(&copy,a & 15,MCHNow());
}

void MCHPoke(uint16_t a,uint8_t d) {
    uint8_t *p = MCHPointer(a);
    if (p != NULL && a < 0xE000) *p = d;
}

void MCHSetROM(int which,const uint8_t *data) {
    if (data == NULL) return;
    if (roms[which] == NULL) roms[which] = malloc(MCH_ROM_SIZE);
    if (roms[which] != NULL) memcpy(roms[which],data,MCH_ROM_SIZE);
}
void MCHChooseROM(int which) { romChosen = which; }
int MCHGetROM(void) { return romChosen; }
const char *MCHROMName(int which) { return (roms[which] == NULL) ? "Not here" : (which == 0) ? "American" : "International"; }

bool MCHInitialise(void) {
    ram = _Allocate(RAM_SIZE);rom = _Allocate(MCH_ROM_SIZE);nothing = _Allocate(PAGE_SIZE);lost = _Allocate(PAGE_SIZE);
    if (ram == NULL || rom == NULL || nothing == NULL || lost == NULL || !CARInitialise() || !BEAMInitialise()) return false;
    memset(nothing,NOTHING_THERE,PAGE_SIZE);
    for (int i = 0;i < PAGES;i++) { readPage[i] = nothing;writePage[i] = lost; }
    for (int a = 0xC800;a < 0xE000;a += PAGE_SIZE) if (a < 0xD000 || a >= 0xD800) readPage[a >> PAGE_BITS] = writePage[a >> PAGE_BITS] = ram;
    _Map(0xE000,0x10000,rom);
    MCHBank();
    return SCRInitialise();
}

/**
 * @brief      The reset button : the 6809, the 6522 and the AY-3-8912.
 */
void MCHReset(void) {
    const int which = (roms[romChosen] != NULL) ? romChosen : 0;
    isOn = roms[which] != NULL;
    if (!isOn) return;
    memcpy(rom,roms[which],MCH_ROM_SIZE);
    memset(ayRegisters,0,sizeof(ayRegisters));aySelected = 0;
    VIAReset(&via6522,clockNow);
    VIASetPortInputs(&via6522,VIA_PORT_B,0xFF,clockNow);
    IMGReset(clockNow);BEAMReset(clockNow);AUDReset(clockNow);PADReset();
    memset(&pins,0,sizeof(pins));pins.b = PB_STILL | PB_DISABLED | PB_BANK;
    _Pins(clockNow);
    MCHBank();
    CPUReset(&cpu6809);
}

/**
 * @brief      Turn it off and on. Its time goes on. The ROM's random numbers begin with two bytes of RAM that it never sets, and don't work
 *             if they are 0, which a real one's wouldn't be.
 */
#define SEED            (0x7E)

void MCHPower(void) {
    memset(ram,0,RAM_SIZE);
    ram[SEED] = 0x5A;ram[SEED + 1] = 0x37;
    MCHReset();
}

/**
 * @brief      Run it for 30000 cycles.
 */
void KEEPINRAM(MCHRunFrame)(bool draw) {
    static int64_t end = 0;
    #ifdef CPU_DEBUGGER
    DBGNewFrame();
    #endif
    if (!isOn) return;
    SCRAllow(draw);
    PADUpdate();
    CPUSetFIRQ(&cpu6809,!(PADButtons() & 0x08));                                    // The first player's button 4
    const int64_t from = clockNow;
    end += MCH_FRAME;
    if (end < clockNow || end > clockNow + MCH_FRAME) end = clockNow + MCH_FRAME;
    while (clockNow < end) {
        #ifdef CPU_DEBUGGER
        DBGExecute(end - clockNow);
        if (!COMAppRunning()) break;                                                // (The debugger has it stopped, and it is being closed.)
        #else
        MCHExecute(end - clockNow);
        #endif
    }
    _Follow(clockNow);
    BEAMRun(clockNow);
    AUDAdvance(clockNow);
    MCHGetStatistics()->cycles += clockNow - from;
}
