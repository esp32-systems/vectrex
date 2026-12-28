#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      getroms.py
#       Purpose :   Finds the Vectrex's ROM in your files.
#       Date :      27th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 getroms.py <directory or .zip> [...]
#
#       The ROM is looked for in what you have, and in zip files, by its SHA-256, whatever it is called. It is put in
#       build/roms/vectrex with its right name, where the PC's emulator looks as well as in /systems/roms/vectrex on its
#       storage. "control.py roms" sends it from there to the SD card. Nothing is downloaded : it is Coleco's. See
#       documents/roms.md. The one without the title's wait, and others that people have altered, aren't taken.
#
import hashlib,os,sys,zipfile

TARGET = os.path.join(os.path.dirname(os.path.abspath(__file__)),"../../build/roms/vectrex")
NAME,SIZE = "313_10031-4005_73108a.u2",8192
SHA = "990bf1956f10207d8781b619eb74f89b00d921c8d45c95c334c16c8cceca09ad"

def Files(source):                                                              # (where, size, a function to read it) of each
    if os.path.isfile(source): paths = [source]
    else: paths = [os.path.join(base,name) for base,_,names in os.walk(source) for name in sorted(names)]
    for path in paths:
        if path.lower().endswith(".zip") and zipfile.is_zipfile(path):
            with zipfile.ZipFile(path) as z:
                for info in z.infolist(): yield path + " : " + info.filename,info.file_size,lambda: z.read(info)
        else: yield path,os.path.getsize(path),lambda: open(path,"rb").read()

def Main(sources):
    for source in sources:
        for where,size,read in Files(source):
            if size != SIZE: continue
            data = read()
            if hashlib.sha256(data).hexdigest() != SHA: continue
            os.makedirs(TARGET,exist_ok = True)
            with open(os.path.join(TARGET,NAME),"wb") as f: f.write(data)
            print("{0} : {1}\nIt is in {2}".format(NAME,where,os.path.normpath(TARGET)))
            return
    sys.exit("The ROM isn't there")

if __name__ == "__main__": Main(sys.argv[1:])
