// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      vec_cartridge.c
//      Purpose :   Cartridges
//      Date :      28th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A file is what is in the ROM, from $0000, with nothing before it. It may be in a ZIP. It begins "g GCE", and a year, or the
//      console says that there isn't one, and plays Mine Storm. That is left to the ROM, as it is what a real one does.
//
//      Up to 32K is an ordinary one. The console tells it nothing but the address, so a smaller chip is seen again and again : a 4K one 8 times.
//      A file that isn't a size that chips are is taken to be in the smallest that it fits, with $FF after it.
//
//      64K is two halves, and the 6522's PB6 says which is there. It is an input until a program changes that, and is then 1, so the
//      second half is what starts. 48K is one with its first half repeated.
//

//      Animaction has 2K of RAM as well, after its 8K. Nothing in its file says so, so it is known by its name.
//

#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include "common_module.h"
#include "storage_module.h"
#include "archive_module.h"
#include "vec_module.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define ORDINARY        (0x8000)
#define BANKED          (0x10000)
#define MOST_FILE       (0x10000)
#define SLACK           (256)                                                       // A file of 32K or 64K can have this much rubbish after it
#define NOTHING_THERE   (0x01)                                                      // As in vec_machine.c
#define MOST_READ       (4 * 1024 * 1024)                                           // Of a ZIP
#define READ_SIZE       (65536)
#define SMALLEST        (0x800)                                                     // Of a chip

CARTRIDGE cartridge;
static uint8_t *image = NULL;
static char where[FS_MAXFILENAMESIZE+1] = "";
static char problem[96] = "";

static void *_Allocate(int size) {
    #ifdef RUNTIME
    return malloc(size);
    #else
    void *p = (size <= ORDINARY) ? heap_caps_malloc(size,MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL) : NULL; // (Quicker, if there is room)
    return (p != NULL) ? p : heap_caps_malloc(size,MALLOC_CAP_8BIT | MALLOC_CAP_SPIRAM);
    #endif
}

static void _Remove(void) {
    memset(image,NOTHING_THERE,ORDINARY);
    cartridge = (CARTRIDGE){ .data = image,.size = 0 };
    where[0] = '\0';
}

bool CARInitialise(void) {
    image = _Allocate(ORDINARY);
    if (image != NULL) _Remove();
    return image != NULL;
}

const char *CARWhere(void) { return where; }
const char *CARProblem(void) { return problem; }
static bool _Fails(const char *why) { snprintf(problem,sizeof(problem),"%s",why);LOG("%s",problem);return false; }

static uint32_t _Check(const uint8_t *data,int size) {
    uint32_t crc = 0xFFFFFFFF;
    for (int i = 0;i < size;i++) { crc ^= data[i];for (int b = 0;b < 8;b++) crc = (crc >> 1) ^ ((crc & 1) ? 0xEDB88320 : 0); }
    return ~crc;
}

static bool _IsWanted(const char *name,uint32_t size) {
    const char *dot = strrchr(name,'.');
    return dot != NULL && size <= MOST_FILE + SLACK && size > 0 && (strcasecmp(dot,".vec") == 0 || strcasecmp(dot,".gam") == 0 || strcasecmp(dot,".bin") == 0 || strcasecmp(dot,".rom") == 0);
}

bool CARInsertData(const char *name,const uint8_t *data,int size) {
    if (size > 4 && memcmp(data,"PK\x03\x04",4) == 0) {
        ARCENTRY entry;
        if (!ARCFind(data,size,0,_IsWanted,&entry)) return _Fails("There is no .vec, .bin, .gam or .rom file in the ZIP");
        uint8_t *file = ARCExtract(data,size,&entry);
        if (file == NULL) return _Fails("The ZIP is damaged");
        const bool ok = (entry.size < 4 || memcmp(file,"PK\x03\x04",4) != 0) && CARInsertData(name,file,entry.size);
        free(file);
        return ok;
    }
    CARTRIDGE c = { .isIn = true };
    if (size <= 0 || size > MOST_FILE + SLACK) return _Fails("It isn't the size of a cartridge");
    c.check = _Check(data,size);
    c.hasRAM = size > 32 && size <= CAR_RAM && memcmp(data + 17,"ANIMACTION",10) == 0;
    c.isMineStorm3D = size > 32 && memcmp(data + 17,"3D MINE STORM",13) == 0;
    if (size > MOST_FILE) size = MOST_FILE;
    if (size > ORDINARY && size <= ORDINARY + SLACK) size = ORDINARY;
    c.size = size;c.hasBanks = size > ORDINARY;
    const int room = c.hasBanks ? BANKED : ORDINARY;
    uint8_t *p = _Allocate(room);
    if (p == NULL) return _Fails("There isn't enough memory for it");
    int chip = SMALLEST;
    while (chip < size) chip *= 2;
    memset(p,0xFF,chip);memcpy(p,data,size);
    if (c.hasBanks && size <= ORDINARY + ORDINARY / 2) memcpy(p + ORDINARY + ORDINARY / 2,p + ORDINARY,ORDINARY / 2);
    for (;chip < room;chip *= 2) memcpy(p + chip,p,chip);
    free(image);image = p;
    c.data = p;
    cartridge = c;
    snprintf(where,sizeof(where),"%s",name);
    problem[0] = '\0';
    LOG("%d bytes, %08X%s%s",size,(unsigned)c.check,c.hasBanks ? ", in two halves" : "",
        memcmp(p + (c.hasBanks ? ORDINARY : 0),"g GCE",5) == 0 ? "" : ". The console won't start it");
    return true;
}

bool CARInsert(const char *name) {
    if (name[0] == '\0') { _Remove();return true; }
    const int32_t h = FSOpenMode((char *)name,FSMODE_READ);
    if (h < 0) return _Fails("It can't be read");
    const int32_t size = FSSize(h);
    uint8_t *data = (size > 0 && size <= MOST_READ) ? _Allocate(size) : NULL;
    bool ok = data != NULL;
    for (int32_t at = 0;at < size && ok;at += READ_SIZE) {
        const int32_t count = (size - at < READ_SIZE) ? size - at : READ_SIZE;
        STGLoading();                                                               // Flash the LED
        ok = FSRead(h,data + at,count) == count;
    }
    FSClose(h);
    ok = ok ? CARInsertData(name,data,size) : _Fails("It can't be read");
    free(data);
    return ok;
}
