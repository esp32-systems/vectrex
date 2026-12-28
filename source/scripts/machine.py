#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      machine.py
#       Purpose :   What belongs to the Vectrex in control.py.
#       Date :      27th December 2026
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
CPU = "The Z80"
REGISTERS = [ "AF","BC","DE","HL","IX","IY","SP","PC","AF'","BC'","DE'","HL'","I","R","IM","IFF" ]
FLAGS = ("AF","SZYHXPNC")
JOYSTICK = { "up":1,"right":2,"down":4,"left":8,"fire":16,"fire2":32,"purple":64,"blue":128 }
JOYSTICK.update({ str(n):0x100 << n for n in range(10) })
JOYSTICK.update({ "star":0x100 << 10,"hash":0x100 << 11 })
PLAYERS = { "p1":"0","p2":"1" }                                                 # (1 and 2 are keys of the keypad.)
MEMORIES = { "vram":("PEEKVRAM","POKEVRAM","the video chip's 16K") }
START_DIRECTORY = "/vectrex"
RATES = [ "60","50" ]

@Command("cart [name | -]","what cartridge is in, or change it","media",(0,1))
def Cart(link,storage,words,args):
    banks,name = (link.Command("CART",*[ Given(w) for w in words ],timeout = 60) + " ").split(" ")[:2]
    ShowIn("cartridge",Text(name) + (", a MegaCart of {0} banks".format(int(banks,16)) if banks != "0" else "") if name else "")

@Command("start <file>","put in a cartridge that is on the storage, and start it","media",(1,1))
def Start(link,storage,words,args):
    link.Command("CART",Name(words[0]),timeout = 60)

@Command("reset [button]","turn it off and on, or press its reset button",words = (0,1))
def Reset(link,storage,words,args):
    if words not in ([],[ "button" ]): raise ControlError("usage : reset [button]")
    link.Command("RESET",*([ "1" ] if words else []))

@Command("rate [60 | 50]","show or set the frames in a second : American, or European",words = (0,1))
def Rate(link,storage,words,args):
    if words and words[0] not in RATES: raise ControlError("usage : rate [60 | 50]")
    print(RATES[int(link.Command("HZ50",*[ str(RATES.index(w)) for w in words ]),16)] + "Hz")

@Command("spin [p1 | p2] <steps>","turn a controller's spinner, or the ball : -40 to 40, right is more","input",(1,2))
def Spin(link,storage,words,args):
    player = PLAYERS[words[0]] if words[0] in PLAYERS else "0"
    steps = int(words[-1])
    link.Command("SPIN",player,"{0:X}".format(abs(steps)),"1" if steps < 0 else "0")

@Command("video","the video chip's registers, status and address","memory")
def Video(link,storage,words,args):
    values = link.Command("VREGS").split()
    print("registers {0}, status {1}, address {2}".format(" ".join(values[:8]),*values[8:]))
