#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      machine.py
#       Purpose :   What belongs to the Vectrex in control.py.
#       Date :      28th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       control.py is the same in every emulator. The settings, and what they do, are at its start.
#
# *******************************************************************************************
# *******************************************************************************************

import time
from control import *

NAME = "the Vectrex"
GREETING = "VECTREXCONTROL"
ROMS = "vectrex"
HAS = "try turbo sound network profile load joy regs"
CPU = "The 6809"
FRAME_RATE = 50                                                                 # What frames are here : 30000 cycles
REGISTERS = [ "A","B","X","Y","U","S","PC","DP","CC" ]
FLAGS = ("CC","EFHINZVC")
JOYSTICK = { "up":1,"right":2,"down":4,"left":8,"b1":16,"b2":32,"b3":64,"b4":128 }
START_DIRECTORY = "/software/vectrex"
VIA = "ORB ORA DDRB DDRA T1C-L T1C-H T1L-L T1L-H T2C-L T2C-H SR ACR PCR IFR IER ORA'".split()

@Command("cart [name | -]","what cartridge is in, or change it","media",(0,1))
def Cart(link,storage,words,args):
    size,name = (link.Command("CART",*[ Given(w) for w in words ],timeout = 60) + " ").split(" ")[:2]
    ShowIn("cartridge",Text(name) + ", {0} bytes".format(int(size,16)) if name else "")

@Command("start <file>","put in a cartridge that is on the storage, and start it","media",(1,1))
def Start(link,storage,words,args):
    link.Command("CART",Name(words[0]),timeout = 60)

@Command("reset [button]","turn it off and on, or press its reset button",words = (0,1))
def Reset(link,storage,words,args):
    if words not in ([],[ "button" ]): raise ControlError("usage : reset [button]")
    link.Command("RESET",*([ "1" ] if words else []))

@Command("rom [0 | 1]","show or set the console's ROM : 0 the American, 1 the international",words = (0,1))
def Rom(link,storage,words,args):
    print([ "American","international" ][int(link.Command("ROM",*words),16)])

@Command("stick [player] <x> <y> [seconds]","hold a stick anywhere : -128 to 127, right and up are more","input",(2,4))
def Stick(link,storage,words,args):
    player = "0"
    if len(words) > 2 and words[0] in PLAYERS: player,words = PLAYERS[words[0]],words[1:]
    x,y = [ int(w) & 0xFF for w in words[:2] ]
    link.Command("STICK",player,"{0:02X}{1:02X}".format(x,y))
    time.sleep(float(words[2]) if len(words) > 2 else 0.5)
    link.Command("STICK",player,"0")

@Command("pen <x> <y> | up","put the light pen on the glass there, in pixels of 576 x 720, or take it off","input",(1,2))
def Pen(link,storage,words,args):
    if len(words) == 2: link.Command("PEN","1",*[ "{0:X}".format(int(w)) for w in words ])
    elif words == [ "up" ]: link.Command("PEN","0")
    else: raise ControlError("usage : pen <x> <y> | up")

@Command("chips","the 6522's registers, and the sound chip's","memory")
def Chips(link,storage,words,args):
    values = link.Command("CHIPS").split()
    print("6522   " + "  ".join("{0} {1}".format(n,v) for n,v in zip(VIA,values)))
    print("8912   " + " ".join(values[16:]))

@Command("lines [file]","the lines of the last picture, in 16ths of a pixel : x y x y brightness colour","memory",(0,1))
def Lines(link,storage,words,args):
    link.Command("PAUSE")
    lines,count = [],1
    while len(lines) < count:
        reply = link.Command("LINES","{0:X}".format(len(lines))).split()
        if len(reply) < 2: break
        count = int(reply[0],16)
        lines += [ r.replace(","," ") for r in reply[1:] ]
    link.Command("RESUME")
    if words:
        with open(words[0],"w") as f: f.write("\n".join(lines) + "\n")
        print("{0} lines".format(len(lines)))
    else: print("\n".join(lines))
