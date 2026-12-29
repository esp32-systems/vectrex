#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      run.py
#       Purpose :   Check the memory, the beam, the picture, sound, controllers and cartridges
#       Date :      28th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 run.py              It needs nothing else, and not the console's ROM : there is a small one here instead.
#
#       A test is a program in a cartridge, as bytes : there are few enough of them. It leaves its answers in RAM, from $C880, or in the
#       lines, the picture or the sound, which are saved when the emulator ends.
#
# *******************************************************************************************
# *******************************************************************************************

import math,os,struct,subprocess,sys,tempfile,zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
PROGRAM = os.path.join(HERE,"../../../build/vectrex")
CLOCK = 1500000
RATE = 48000
UNIT = 17740 / 65536                                                            # 16ths of a pixel for a DAC's 1 in a cycle
MIDDLE = (288 * 16,360 * 16)
ORB,ORA,DDRB,DDRA,T1L,T1H,T2L,T2H,SR,ACR,PCR,IFR,IER = [ 0xD000 + n for n in (0,1,2,3,4,5,8,9,10,11,12,13,14) ]
ANSWER = 0xC880
wrong = 0

def Check(name,ok,why = ""):
    global wrong
    wrong += not ok
    print("{0:<60} {1} {2}".format(name,"ok" if ok else "WRONG","" if ok else why))

# *******************************************************************************************
#
#                                    Making programs
#
# *******************************************************************************************

class Code:
    def __init__(self): self.data,self.labels = bytearray(),{}
    def __call__(self,*items):
        self.data += bytes(i & 0xFF for i in items)
        return self
    def At(self,opcode,a): return self(opcode,a >> 8,a)                         # An instruction with an address
    def Put(self,a,v): return self(0x86,v).At(0xB7,a)                           # lda # : sta (7 cycles, and it is written in the last)
    def Keep(self,a,n): return self.At(0xB6,a).At(0xB7,ANSWER + n)              # lda : sta
    def Label(self,name): self.labels[name] = len(self.data);return self
    def Back(self,opcode,name): return self(opcode,self.labels[name] - (len(self.data) + 2)) # A branch back

def ROM():                                                                      # Starts the cartridge at $0010
    r = bytearray(b"\xFF" * 0x2000)
    r[0:7] = b"\x10\xCE\xCB\xEA\x7E\x00\x10"                                   # lds #$CBEA : jmp $0010
    for v,a in ((0x1FF6,0xCBF5),(0x1FF8,0xCBF8),(0x1FFE,0xE000)): struct.pack_into(">H",r,v,a)
    return bytes(r)

def Cartridge(program,size = 0x1000):
    c = Code()
    c.data += b"g GCE TEST".ljust(16,b"\0")
    program(c)
    c.Label("stop").Back(0x20,"stop")
    return bytes(c.data).ljust(size,b"\xFF")

def Setup(c): c.Put(DDRB,0x9F).Put(DDRA,0xFF).Put(ACR,0x80).Put(PCR,0xCC).Put(ORB,0x81)
def Choose(c,which,v): c.Put(ORA,v).Put(ORB,0x80 | (which << 1)).Put(ORB,0x81) # 0 Y, 1 the offset, 2 brightness, 3 sound

def Run(cartridge,*options,frames = 20,name = "test.vec",ok = True):
    """Run it, and what it left : the 6809's memory, the lines, the picture as 1280 x 720 of 3 bytes, and the samples."""
    with tempfile.TemporaryDirectory() as d:
        os.makedirs(d + "/systems/roms/vectrex")
        with open(d + "/systems/roms/vectrex/exec_rom.bin","wb") as h: h.write(ROM())
        with open(os.path.join(d,name),"wb") as h: h.write(cartridge)
        r = subprocess.run([ PROGRAM,"-storage",d,"-headless","-speed","0","-frames",str(frames),"-load",os.path.join(d,name),"-dump",d + "/m",
                             "-screenshot",d + "/p","-samples",d + "/s","-lines",d + "/l" ] + list(options),capture_output = True,text = True,timeout = 60)
        if r.returncode != 0:
            if ok: sys.exit("It failed : " + r.stdout + r.stderr)
            return None,None,None,r.stdout
        memory,picture,sound = [ open(d + "/" + f,"rb").read() for f in "mps" ]
        with open(d + "/l") as h: lines = [ tuple(int(n) for n in l.split()) for l in h ]
        return memory,lines,picture[picture.index(b"255\n") + 4:],struct.unpack("<{0}h".format(len(sound) // 2),sound)[::2]

def Answer(cartridge,count,*options,**more): return list(Run(cartridge,*options,**more)[0][ANSWER:ANSWER + count])

# *******************************************************************************************
#
#                                         Memory, and time
#
# *******************************************************************************************

def Memory():
    def Program(c):
        c.Put(0xC900,0x5A).Keep(0xCD00,0)
        c.Put(0x0800,0x12).Keep(0x0800,1)
        c.Put(0xE100,0x12).Keep(0xE100,2)
        c.Keep(0x9000,3)
        c.Put(DDRA,0xFF).Put(0xD7F1,0x77).Keep(0xD001,4)
        c.Put(0xD8F3,0xFF).Put(0xDA01,0x66).Keep(0xD001,5).Keep(0xCA01,6)
    a = Answer(Cartridge(Program),7)
    Check("RAM is there twice",a[0] == 0x5A)
    Check("ROM can't be written",a[1:3] == [ 0xFF,0xFF ],str(a))
    Check("Nothing is at $9000",a[3] == 1,str(a))
    Check("The 6522 is everywhere from $D000",a[4] == 0x77,str(a))
    Check("and from $D800, with RAM",a[5:7] == [ 0x66,0x66 ],str(a))

    def Timer(c):                                                               # What T2 counts between two reads that are 5 + 5 + 20 cycles apart
        c.Put(T2L,0xFF).Put(T2H,0x40)
        c.At(0xB6,T2L).At(0xF6,0xC900)(*[ 0x12 ] * 10).At(0xF6,T2L)             # lda : ldb : 10 nops : ldb
        c.At(0xFD,ANSWER)                                                       # std
    a = Answer(Cartridge(Timer),2)
    Check("Timer 2 counts the 6809's cycles",(a[0] - a[1]) & 0xFF == 30,str(a))

# *******************************************************************************************
#
#                                    The beam, and its picture
#
# *******************************************************************************************

def Draw(x,y,scale,z = 0x60,offset = 0,before = None):                          # A line from the middle, in each picture
    def Program(c):
        Setup(c)
        c.Label("again").Put(T2L,0x30).Put(T2H,0x75).Put(PCR,0xCC)
        Choose(c,1,offset);Choose(c,2,z);Choose(c,0,y)
        c.Put(ORA,x).Put(PCR,0xCE)
        if before: before(c)
        c.Put(T1L,scale).Put(PCR,0xEE).Put(T1H,0)
        c.Label("ramp").At(0xB6,IFR)(0x84,0x40).Back(0x27,"ramp")               # lda : anda : beq
        c(*[ 0x12 ] * 4).Put(PCR,0xCE)                                          # (The analogue parts are about 13 cycles late.)
        c.Label("wait").At(0xB6,IFR)(0x84,0x20).Back(0x27,"wait")
        c.At(0x7E,16 + 0).data                                                  # jmp
        c.data[-2:] = struct.pack(">H",c.labels["again"])
    return Cartridge(Program)

def Longest(lines): return max(lines,key = lambda l: math.hypot(l[2] - l[0],l[3] - l[1])) if lines else (0,) * 6

def Beam():
    for x,y,scale in ((100,0,100),(-100,0,100),(0,100,127),(0,-50,200),(80,60,150),(-20,-120,80)):
        l = Longest(Run(Draw(x,y,scale))[1])
        should = [ MIDDLE[0],MIDDLE[1],MIDDLE[0] + x * (scale + 1.5) * UNIT,MIDDLE[1] - y * (scale + 1.5) * UNIT ]
        Check("A line of {0},{1} for {2} cycles".format(x,y,scale),all(abs(a - b) <= 40 for a,b in zip(l,should)),"{0} {1}".format(l,[ int(s) for s in should ]))
    long,short = [ Longest(Run(Draw(100,0,s))[1]) for s in (150,100) ]
    Check("50 more cycles is 50 longer",abs((long[2] - short[2]) - 5000 * UNIT) <= 2,str(long[2] - short[2]))
    l = Longest(Run(Draw(100,40,100,offset = 40))[1])
    Check("The offset is taken from both",abs(l[3] - MIDDLE[1]) <= 1 and abs(l[2] - MIDDLE[0] - 60 * 101.5 * UNIT) <= 25,str(l))
    b = [ Longest(Run(Draw(100,0,100,z = z))[1])[4] for z in (0x20,0x40,0x60) ]
    Check("Brightness is in proportion",0 < b[0] < b[1] < b[2] and abs(b[1] - b[0] * 2) <= 3,str(b))
    Check("A negative one is off",Run(Draw(100,0,100,z = 0x90))[1] == [])
    def Moved(c):                                                               # The beam goes on from where it is
        c.Put(T1L,100).Put(T1H,0).Label("first").At(0xB6,IFR)(0x84,0x40).Back(0x27,"first")
        c(*[ 0x12 ] * 8)
    l = Longest(Run(Draw(50,0,100,before = Moved))[1])
    Check("Nothing is drawn while it is off, and it stays there",abs(l[0] - MIDDLE[0] - 50 * 101.5 * UNIT) <= 25,str(l))

    def Pattern(c):                                                             # The shift register's $F0, at 2 cycles a bit, in a long line
        Setup(c);c.Put(ACR,0x98)
        c.Label("again").Put(T2L,0x30).Put(T2H,0x75).Put(PCR,0xCC)
        Choose(c,1,0);Choose(c,2,0x60);Choose(c,0,0)
        c.Put(ORA,100).Put(PCR,0xCE).Put(T1L,200).Put(T1H,0)(*[ 0x12 ] * 10)
        for i in range(4): c.Put(SR,0xF0)(*[ 0x12 ] * 8)
        c.Label("wait").At(0xB6,IFR)(0x84,0x20).Back(0x27,"wait").At(0x7E,0)
        c.data[-2:] = struct.pack(">H",c.labels["again"])
    l = [ m for m in Run(Cartridge(Pattern))[1] if m[2] - m[0] > 100 ]
    Check("The shift register makes dashes of 8 cycles",len(l) == 4 and all(abs(m[2] - m[0] - 800 * UNIT) <= 2 for m in l),str(l))
    Check("and they are 23 cycles apart",len(l) == 4 and all(abs(b[0] - a[0] - 2300 * UNIT) <= 2 for a,b in zip(l,l[1:])),str(l))

def Extras():                                                                   # The light pen, and the 3D Imager
    def Pen(c):
        Setup(c);c.Put(0xC8F0,0)
        c.Label("again").Put(T2L,0x30).Put(T2H,0x75).Put(PCR,0xCC)
        Choose(c,1,0);Choose(c,2,0x60);Choose(c,0,0)
        c.Put(ORA,100).Put(PCR,0xCE).Put(IFR,2).Put(T1L,150).Put(PCR,0xEE).Put(T1H,0)
        for n in range(2): c(*[ 0x12 ] * 25).Keep(IFR,n)                        # After about 60 cycles, and 120
        c(*[ 0x12 ] * 20).Put(PCR,0xCE).Label("wait").At(0xB6,IFR)(0x84,0x20).Back(0x27,"wait").At(0x7E,0)
        c.data[-2:] = struct.pack(">H",c.labels["again"])
    cart = Cartridge(Pen)
    for x,y,should in ((348,360,[ 1,1 ]),(448,360,[ 0,1 ]),(448,500,[ 0,0 ])):
        a = [ (v >> 1) & 1 for v in Answer(cart,2,"-pen","{0},{1}".format(x,y)) ]
        Check("The light pen at {0},{1}".format(x,y),a == should,str(a))
    Check("and nothing without it",[ v & 2 for v in Answer(cart,2) ] == [ 0,0 ])

    def Wheel(drives,listens = True):
        def Program(c):                                                         # The motor on for 10ms or none of 20, counting the hole
            Setup(c);Registers(c,{ 7:0x7F });c.Put(IER,0x82 if listens else 0x02);c.Put(ANSWER,0).Put(IFR,2)
            c.Label("again").Put(T2L,0x30).Put(T2H,0x75);Choose(c,2,0x60);c.Put(PCR,0xCE);Choose(c,0,100);c.Put(ORA,0)
            c.Put(PCR,0xEE).Put(T1L,60).Put(T1H,0)(*[ 0x12 ] * 40).Put(PCR,0xCC)
            if drives:
                Registers(c,{ 14:0 });c.At(0x8E,1000).Label("on")(0x30,0x1F).Back(0x26,"on");Registers(c,{ 14:0x40 }) # ldx : leax -1,x : bne
            c.Label("wait").At(0xB6,IFR)(0x84,0x20).Back(0x27,"wait")           # (Port A's register isn't used here, as that clears CA1's flag.)
            c.At(0xB6,IFR)(0x85,2)(0x27,3).At(0x7C,ANSWER)                      # lda : bita #2 : beq : inc
            c.At(0x7E,0);c.data[-2:] = struct.pack(">H",c.labels["again"])
        return Cartridge(Program)
    m,l,p,s = Run(Wheel(True),"-imager","1",frames = 200)
    Check("The 3D Imager's wheel turns, and says so",m[ANSWER] > 20,str(m[ANSWER]))
    Check("and its lines have colours",l != [] and all(1 <= n[5] <= 3 for n in l),str(l))
    l = Run(Wheel(True),"-imager","2",frames = 200)[1]
    Check("or are for glasses",l != [] and all(n[5] in (1,4) for n in l),str(l))
    lit = []
    for frames in range(200,210):                                               # One eye's line is on the last picture's, for the other
        p = Run(Wheel(True),"-imager","2","-fade","3",frames = frames)[2]
        lit.append(max(((min(p[at],p[at + 1]),p[at],p[at + 1]) for at in range((350 * 1280 + 352) * 3,(350 * 1280 + 352 + 576) * 3,3)),default = 0))
    Check("and what both see in one place is lit for both",any(n[0] > 90 for n in lit),str(lit))
    for name,cart in (("turn it",Wheel(False)),("listen to it",Wheel(True,False))):
        m,l,p,s = Run(cart,"-imager","1",frames = 200)
        Check("and not for a program that doesn't " + name,m[ANSWER] == 0 and l != [] and all(n[5] == 0 for n in l),str(l))

def Pixel(picture,x,y):
    at = (y * 1280 + 352 + x) * 3
    return picture[at + 1]

def Picture():
    for glow in range(3):
        p = Run(Draw(100,0,150),"-glow",str(glow))[2]
        column = [ Pixel(p,350,y) for y in range(350,371) ]
        Check("A line is brightest in its middle, glow {0}".format(glow),max(column) > 120 and column.index(max(column)) in (9,10) and column[0] == column[20] == 0,str(column))
    Check("and it is only as long as it is",Pixel(p,280,360) == 0 and Pixel(p,295,360) > 100 and Pixel(p,600,360) == 0)
    p = Run(Draw(100,100,150),"-glow","0")[2]
    Check("One at 45 degrees",all(Pixel(p,288 + n,359 - n) > 100 and Pixel(p,288 + n,360 + n) == 0 for n in range(10,240,7)),str([ Pixel(p,288 + n,359 - n) for n in range(10,240,7) ]))
    def Turns(c):                                                               # Along in one picture, and down in the next
        c.At(0xB6,0xC900)(0x43).At(0xB7,0xC900).At(0xB6,0xC900)(0x84,100).At(0xB7,ORA).Put(PCR,0xCE)
    for fade,(low,high) in enumerate(((0,0),(20,110),(50,160),(110,230))):
        q = Run(Draw(0,60,150,before = Turns),"-fade",str(fade))[2]
        ends = sorted([ max(Pixel(q,288 + dx,340 - 0 + dy) for dx in range(-3,4) for dy in range(-3,4)),max(Pixel(q,360 + dx,317 + dy) for dx in range(-3,4) for dy in range(-3,4)) ])
        Check("The one before is dimmer, fade {0}".format(fade),low <= ends[0] <= high and ends[1] > 150,str(ends))

# *******************************************************************************************
#
#                                             The sound
#
# *******************************************************************************************

def Pitch(s):                                                                   # How often it goes up through its middle, a second
    middle = (max(s) + min(s)) / 2
    ups = [ i + (middle - s[i]) / (s[i + 1] - s[i]) for i in range(len(s) - 1) if s[i] < middle <= s[i + 1] ]
    return 0 if len(ups) < 2 else (len(ups) - 1) * RATE / (ups[-1] - ups[0])

def Registers(c,values):                                                        # Of the AY-3-8912
    for r,v in values.items():
        c.Put(ORA,r).Put(ORB,0x99).Put(ORB,0x81).Put(ORA,v).Put(ORB,0x91).Put(ORB,0x81)

def Play(values):
    def Program(c): Setup(c);Registers(c,values)
    return Run(Cartridge(Program),frames = 70)[3][RATE // 4:RATE * 5 // 4]

def Sound():
    for voice,n in ((0,200),(1,1000),(2,40)):
        is_,should = Pitch(Play({ voice * 2:n & 255,voice * 2 + 1:n >> 8,7:0x3F & ~(1 << voice),8 + voice:15 })),CLOCK / 16 / n
        Check("Voice {0} at {1} is {2:.1f}Hz".format(voice + 1,n,should),abs(is_ - should) < should * 0.001,"{0:.1f}".format(is_))
    s = Play({ 0:200,1:0,7:0x3F,8:0 })
    Check("Silence is silent",max(s) == min(s),"{0} {1}".format(min(s),max(s)))
    s = Play({ 0:200,2:201,4:203,7:0x38,8:15,9:15,10:15 })
    Check("All three at their loudest fit",max(s) < 32767 and min(s) > -32768 and max(s) - min(s) > 15000,"{0} {1}".format(min(s),max(s)))
    def Square(c):                                                              # The DAC, up and down each 7 + 7 + 7 + 7 + wait
        Setup(c);c.Put(ORB,0x86)
        c.Label("again").Put(ORA,0x60)(0xC6,100).Label("a")(0x5A).Back(0x26,"a").Put(ORA,0xA0)(0xC6,100).Label("b")(0x5A).Back(0x26,"b").Back(0x20,"again")
    is_,should = Pitch(Run(Cartridge(Square),frames = 70)[3][RATE // 4:RATE * 5 // 4]),CLOCK / (2 * (7 + 2 + 500) + 3)
    Check("The DAC makes a sound, at {0:.1f}Hz".format(should),abs(is_ - should) < should * 0.001,"{0:.1f}".format(is_))

# *******************************************************************************************
#
#                                 Controllers, and cartridges
#
# *******************************************************************************************

def Controllers():
    def Program(c):
        Setup(c);Registers(c,{ 7:0x3F })
        for i,b in enumerate((0x7C,0xC8,0x8A,0xA6,0xE4,0x8A,0x40,0xA7,0xE4,0x3B)): c.Put(0xCBF5 + i,b)
        c(0x1C,0xBF)                                                            # andcc #$BF : allow FIRQs. That was inc $C88A, turn them off, rti
        c.Label("again")
        c.Put(ORA,14).Put(ORB,0x99).Put(ORB,0x81).Put(DDRA,0).Put(ORB,0x89).Keep(ORA,0).Put(ORB,0x81).Put(DDRA,0xFF)
        for i in range(4):
            for n,dac in enumerate((0x40,0xC0)): c.Put(ORA,dac).Put(ORB,0x80 | (i << 1)).Keep(ORB,1 + i * 2 + n).Put(ORB,0x81)
        c.At(0x7E,0);c.data[-2:] = struct.pack(">H",c.labels["again"])
    cart = Cartridge(Program)
    def Held(text): return Answer(cart,11,"-press","5:" + text,frames = 10)
    nothing = Held("-")
    Check("Nothing is held",nothing[0] == 0xFF and nothing[10] == 0,str(nothing))
    Check("The buttons",all(Held(str(n + 1))[0] == 0xFF - (1 << n) and Held("/" + str(n + 1))[0] == 0xFF - (16 << n) for n in range(4)))
    middle = [ (a >> 5) & 1 for a in nothing[1:9] ]
    Check("A stick in the middle is between $C0 and $40",middle == [ 0,1 ] * 4,str(middle))
    for text,which,way in (("r",0,1),("l",0,0),("u",1,1),("d",1,0),("/r",2,1),("/l",2,0),("/u",3,1),("/d",3,0)):
        a = [ (a >> 5) & 1 for a in Held(text)[1:9] ]
        Check("A stick : " + text,a == middle[:which * 2] + [ way ] * 2 + middle[which * 2 + 2:],str(a))
    Check("The first's button 4 is the FIRQ",Held("4")[10] == 1 and Held("3")[10] == 0)
    def Edge(c): Setup(c);c.Label("again").Keep(IFR,0).Back(0x20,"again")
    seen = [ Answer(Cartridge(Edge),1,"-press","5:" + h,frames = 10)[0] & 2 for h in ("/4","/3","4") ]
    Check("and the second's CA1",seen == [ 2,0,0 ],str(seen))

def Cartridges():
    def Small(c): c.Keep(0x1000,0).Keep(0x7000,1).Put(ANSWER + 2,0x77)
    small = Cartridge(Small)
    Check("A 4K one is there 8 times",Answer(small,2) == [ ord("g") ] * 2)
    for name in ("a.vec","a.gam","a.rom","A.BIN"): Check(name + " runs",Answer(small,3,name = name)[2] == 0x77)
    Check("One of an odd size has $FF after it",Answer(Cartridge(lambda c: c.Keep(0x0700,0).Keep(0x0800,1),0x700),2) == [ 0xFF,ord("g") ])
    with tempfile.TemporaryDirectory() as d:
        for packed,how in (("stored",zipfile.ZIP_STORED),("deflated",zipfile.ZIP_DEFLATED)):
            with zipfile.ZipFile(d + "/z","w",how) as z: z.writestr("readme.txt","Not this one");z.writestr("game/a.vec",small)
            with open(d + "/z","rb") as h: Check("A ZIP, " + packed,Answer(h.read(),3,name = "a.zip")[2] == 0x77)
    def More(c): c.Put(0x2345,0x5A).Keep(0x2345,0)
    def Named(c): c(0x12,*b"ANIMACTION");More(c)                                # (Its name is harmless as instructions.)
    Check("Animaction has RAM at $2000, and others haven't",Answer(Cartridge(Named),1) == [ 0x5A ] and Answer(Cartridge(More),1) == [ 0xFF ])
    def Banks(c):                                                               # The same program is in both halves, and a byte that says which
        c.Keep(0x7000,0).Put(ORB,0).Put(DDRB,0xDF).Keep(0x7000,1).Put(ORB,0x40).Keep(0x7000,2).Put(ORB,0).Put(DDRB,0x9F).Keep(0x7000,3)
    half = bytearray(Cartridge(Banks,0x8000));low = bytes(half[:0x7000] + b"\x11" + half[0x7001:]);high = bytes(half[:0x7000] + b"\x22" + half[0x7001:])
    Check("One of 64K : PB6 is the half, and an input is 1",Answer(low + high,4) == [ 0x22,0x11,0x22,0x22 ],str(Answer(low + high,4)))
    for name,data in (("of 70000 bytes",small + b"1" * 65904),("a ZIP that is damaged",b"PK\x03\x04" + b"1" * 1000),("empty",b"")):
        Check("It won't take one " + name,Run(data,ok = False)[0] is None)

for part in (Memory,Beam,Extras,Picture,Sound,Controllers,Cartridges): part()
print("All of it is right" if wrong == 0 else "{0} are wrong".format(wrong))
sys.exit(wrong != 0)
