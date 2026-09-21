#!/usr/bin/env python3
"""Models of the parts uCsim does not have: the I2C slaves, the NTC, the RTC.

Everything before this ran the firmware in a dead world - no slave ever
acknowledged, the ADC was stuck at zero, and the clock never moved. That is a
fair comparison, because it is the same dead world for both images, but it
leaves whole paths unexecuted: the key scan's success branch, the service
parameters, every carry in the clock.

So the peripherals are modelled here, in Python, and attached to a live uCsim
session through pin-level breakpoints. The firmware is not patched and knows
nothing about it.

    panel I2C   P1.6 SCL, P1.7 SDA out - both INVERTED by the 74HCT540
                buffers - and P1.3 SDA in, which is a separate optocoupler
                and is NOT inverted (the driver treats P1.3 == 0 as ACK).
                Slaves: SAA1064 display at 0x38, PCF8574 at 0x20, 0x21, 0x22
                and 0x23. Keys hang off the 0x20 and 0x21 input ports.

    EEPROM I2C  P5.6 SCL, P5.5 SDA, driven directly and READ BACK ON THE SAME
                PIN, so the slave's reply is written onto the pin the master
                released. One 24Cxx at 0x50.

    NTC         the firmware never polls BSY: it reads ADDAT and writes DAPR
                to start the next conversion. So the model loads ADDAT with
                the code for the wanted temperature on every DAPR write.
                40 samples are summed and the sum divided by 10, so a steady
                ADDAT gives Temp_Linearised = 4 * ADDAT before linearisation.

    RTC         the M48T02 is on the external memory bus, so its registers
                are already plain XDATA at 0x07F8..0x07FF and the firmware can
                reach them. What is missing is that they advance. One
                main-loop pass is exactly 25 ms (Loop_WaitTickAndDivide
                divides by 4 and then by 10 to make its 1 Hz flag), so the
                model steps the clock one second every 40 passes - no
                assumption about the crystal is needed.
"""
import re

# ---------------------------------------------------------------- I2C slaves

class PCF8574:
    """Quasi-bidirectional 8-bit port. Writing 1 releases a pin; anything
    pulling it low externally - a key - then reads back 0."""
    def __init__(self, addr):
        self.addr, self.latch, self.pins_low = addr, 0xFF, 0x00

    def start(self, read):  pass
    def write(self, b):     self.latch = b; return True
    def read(self):         return self.latch & ~self.pins_low & 0xFF
    def stop(self):         pass

class SAA1064:
    """Display driver. First byte is the subaddress, then control and the four
    digit bytes, auto-incrementing."""
    def __init__(self, addr=0x38):
        self.addr, self.ptr = addr, 0
        self.reg = [0] * 8
        self.frames = []

    def start(self, read):  self.ptr = None
    def write(self, b):
        if self.ptr is None:
            self.ptr = b & 7
        else:
            self.reg[self.ptr] = b
            self.ptr = (self.ptr + 1) & 7
        return True
    def read(self):         return 0xFF
    def stop(self):
        self.frames.append(tuple(self.reg[1:5]))

class EEPROM24C:
    """24Cxx, one byte of word address. Writes are byte/page writes, reads are
    sequential from the current address."""
    def __init__(self, addr=0x50, size=256, image=None):
        self.addr, self.cell = addr, [0xFF] * size
        for a, v in (image or {}).items():
            self.cell[a] = v
        self.ptr, self.got_addr = 0, False
        self.writes = []

    def start(self, read):  self.got_addr = read      # a read reuses the pointer
    def write(self, b):
        if not self.got_addr:
            self.ptr, self.got_addr = b, True
        else:
            self.cell[self.ptr] = b
            self.writes.append((self.ptr, b))
            self.ptr = (self.ptr + 1) % len(self.cell)
        return True
    def read(self):
        v = self.cell[self.ptr]
        self.ptr = (self.ptr + 1) % len(self.cell)
        return v
    def stop(self):         self.got_addr = False


class I2CBus:
    """Turns a sequence of observed (SCL, SDA) wire levels into transactions.

    Sampled only when the master writes a port, which is enough: the master
    never changes SCL and SDA in one instruction, so every edge is seen.
    `sda()` is what the slave is driving - 0 while it pulls the line down,
    1 once it has released it.

    The acknowledge bit needs its own phase. It is a ninth clock that belongs
    to neither side's eight, and counting it as a data bit leaves the slave
    holding SDA down for the rest of the transaction.
    """
    IDLE, ADDR, WRITE, READ = range(4)

    def __init__(self, slaves):
        self.slaves = {s.addr: s for s in slaves}
        self.prev = None
        self.reset()

    def reset(self):
        self.state, self.bits, self.n = self.IDLE, 0, 0
        self.cur, self.drive, self.shift = None, 1, 0
        self.ack, self.nak, self.ack_by_master = False, False, False

    def sda(self):
        return self.drive

    def step(self, scl, sda):
        if self.prev is None:
            self.prev = (scl, sda); return
        pscl, psda = self.prev
        self.prev = (scl, sda)

        if scl and pscl and psda and not sda:            # START, or repeated
            self.state, self.bits, self.n = self.ADDR, 0, 0
            self.ack, self.drive, self.ack_by_master = False, 1, False
            return
        if scl and pscl and not psda and sda:            # STOP
            if self.cur:
                self.cur.stop()
            self.reset()
            return

        if scl and not pscl:                             # rising: sample
            if self.ack:
                # Only the acknowledge that FOLLOWS A DATA BYTE IN A READ is
                # the master's. The one after the address byte is the slave's,
                # even when the transfer that follows is a read - reading the
                # master's released SDA there and calling it a NAK ends the
                # transfer before the first byte.
                if self.ack_by_master:
                    self.nak = bool(sda)
            elif self.state in (self.ADDR, self.WRITE):
                self.bits = (self.bits << 1) | (1 if sda else 0)
                self.n += 1
            elif self.state == self.READ:
                self.n += 1
            return

        if not scl and pscl:                             # falling: drive
            if self.state == self.IDLE:
                return
            if self.ack:
                self.ack = False
                if self.state == self.READ and not (self.ack_by_master and self.nak):
                    self.shift = self.cur.read() if self.cur else 0xFF
                    self.n = 0
                    self.drive = (self.shift >> 7) & 1
                else:
                    self.drive = 1                       # release the line
                return
            if self.state == self.ADDR and self.n == 8:
                a, rd = self.bits >> 1, self.bits & 1
                self.cur = self.slaves.get(a)
                self.drive = 0 if self.cur else 1        # ACK by pulling low
                if self.cur:
                    self.cur.start(bool(rd))
                self.state = self.READ if rd else self.WRITE
                self.bits, self.n, self.ack, self.nak = 0, 0, True, False
                self.ack_by_master = False               # the slave acks here
                return
            if self.state == self.WRITE and self.n == 8:
                ok = self.cur.write(self.bits) if self.cur else False
                self.drive = 0 if ok else 1
                self.bits, self.n, self.ack = 0, 0, True
                self.ack_by_master = False               # the slave acks here
                return
            if self.state == self.READ:
                if self.n >= 8:
                    self.drive, self.ack, self.n = 1, True, 0
                    self.ack_by_master = True            # the master answers
                else:
                    self.drive = (self.shift >> (7 - self.n)) & 1
            return

# -------------------------------------------------------------------- the NTC

def addat_for(target_dC):
    """The ADC code whose linearised result lands closest to target_dC."""
    best, bd = 0, 1 << 30
    for a in range(256):
        L = 4 * a
        if L <= 590:  L = L * 7 // 10 - 82
        if 590 < L <= 700:  L = L * 4 // 5 - 139
        if 700 < L <= 825:  L = L * 21 // 20 - 315
        if L > 825:  L = L * 14 // 10 - 603
        t = 700 - 5 * (L // 5)
        if abs(t - target_dC) < bd:
            best, bd = a, abs(t - target_dC)
    return best

def temp_of(addat):
    L = 4 * addat
    if L <= 590:  L = L * 7 // 10 - 82
    if 590 < L <= 700:  L = L * 4 // 5 - 139
    if 700 < L <= 825:  L = L * 21 // 20 - 315
    if L > 825:  L = L * 14 // 10 - 603
    return 700 - 5 * (L // 5)

# -------------------------------------------------------------------- the RTC

RTC_BASE = 0x07F8       # control, sec, min, hour, day, date, month, year

def bcd(n):
    return (n // 10) * 16 + n % 10

class M48T02:
    """Only the timekeeping half - the 2 KB of RAM is already XDATA."""
    def __init__(self, hh=7, mm=30, ss=0):
        self.h, self.m, self.s = hh, mm, ss
        self.last = None

    def regs(self):
        return [0x00, bcd(self.s), bcd(self.m), bcd(self.h), 0x01, 0x01, 0x01, 0x01]

    def tick(self):
        self.s += 1
        if self.s == 60:
            self.s, self.m = 0, self.m + 1
        if self.m == 60:
            self.m, self.h = 0, self.h + 1
        if self.h == 24:
            self.h = 0

    def adopt(self, regs):
        """the firmware has just set the time (M48T02 WRITE bit)"""
        self.s = (regs[1] >> 4) * 10 + (regs[1] & 15)
        self.m = (regs[2] >> 4) * 10 + (regs[2] & 15)
        self.h = ((regs[3] & 0x30) >> 4) * 10 + (regs[3] & 15)
