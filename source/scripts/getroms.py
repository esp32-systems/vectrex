#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      getroms.py
#       Purpose :   Finds the Vectrex's ROMs in your files.
#       Date :      28th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 getroms.py <directory or .zip> [...]
#
#       The ROMs are looked for in what you have, and in zip files, by their SHA-256, whatever they are called. They are put in
#       build/roms/vectrex with their right names, where the PC's emulator looks as well as in /systems/roms/vectrex on its
#       storage. "control.py roms" sends them from there to the SD card. Nothing is downloaded. See documents/roms.md.
#
import hashlib,os,sys,zipfile

TARGET = os.path.join(os.path.dirname(os.path.abspath(__file__)),"../../build/roms/vectrex")
SIZE = 8192
ROMS = {                                                                        # SHA-256 : (its name, what it is, is it needed)
    "320ccdcc1b5632ebde310b6416c26f49e2faa02c6b485a5e142a22dc616d0d14":("exec_rom.bin","the American console",True),
    "b3fbff942ea6e5ccf23c64fd20600d9517dd89d65e7edd9f676fe58804d79263":("exec_rom_intl_284001-1.bin","the international one",False)
}

def Files(source):                                                              # (where, size, a function to read it) of each
    if os.path.isfile(source): paths = [source]
    else: paths = [os.path.join(base,name) for base,_,names in os.walk(source) for name in sorted(names)]
    for path in paths:
        if path.lower().endswith(".zip") and zipfile.is_zipfile(path):
            with zipfile.ZipFile(path) as z:
                for info in z.infolist(): yield path + " : " + info.filename,info.file_size,lambda: z.read(info)
        else: yield path,os.path.getsize(path),lambda: open(path,"rb").read()

def Main(sources):
    found = {}
    for source in sources:
        for where,size,read in Files(source):
            if size != SIZE: continue
            data = read()
            rom = ROMS.get(hashlib.sha256(data).hexdigest())
            if rom is None or rom[0] in found: continue
            found[rom[0]] = True
            os.makedirs(TARGET,exist_ok = True)
            with open(os.path.join(TARGET,rom[0]),"wb") as f: f.write(data)
            print("{0} : {1}".format(rom[0],where))
    for name,what,needed in ROMS.values():
        if name not in found: print("{0} isn't there : {1}{2}".format(name,what,", which is needed" if needed else ", which can be left out"))
    if found: print("They are in " + os.path.normpath(TARGET))
    sys.exit(0 if "exec_rom.bin" in found else 1)

if __name__ == "__main__": Main(sys.argv[1:])
