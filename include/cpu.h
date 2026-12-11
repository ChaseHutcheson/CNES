//
// Created by chasehutch on 11/2/26.
//

#ifndef INC_6502_EMULATOR_CPU_H
#define INC_6502_EMULATOR_CPU_H

#include "bus.h"
#include <cstdint>
#include <iostream>
#include <ostream>

class CPU
{
   public:
    CPU(Bus* mem);

    // Runtime
    size_t cycleCount = 0;
    bool pageCrossed = false;
    uint16_t effectiveAddr;

    void step();
    void reset();


    /* Instructions */
    struct Instruction {
        const char* mnemonic = "";
        void (CPU::*addrMode)() = nullptr;
        void (CPU::*operation)() = nullptr;
        uint8_t cycles = 0;
        bool pageCrossing = false;
    };
    static const Instruction table[256];

    /* Testing */
    struct CPUState {
        uint16_t PCState;
        uint8_t AState;
        uint8_t XState;
        uint8_t YState;
        uint8_t SRState;
        uint8_t SPState;
    };
    void setCPUState(CPUState state);


    /* Helper Functions */
    int getProgramCounter() const { return PC; };
    int getAccumulator() const { return A; };
    int getXRegister() const { return X; };
    int getYRegister() const { return Y; };
    int getStatusRegister() const { return SR; };
    int getStackPointer() const { return SP; };

   private:
    // Registers
    uint16_t PC;
    uint8_t A;
    uint8_t X;
    uint8_t Y;
    uint8_t SR;
    uint8_t SP;

    // Bus
    Bus* bus;

    void setCarryFlag_() { SR |= (1 << 0);}
    void setZeroFlag_(){ SR |= (1 << 1);}
    void setInterruptDisableFlag_(){ SR |= (1 << 2);}
    void setDecimalModeFlag_(){ SR |= (1 << 3);}
    void setOverflowFlag_(){ SR |= (1 << 6);}
    void setNegativeFlag_(){ SR |= (1 << 7);}

    void clearCarryFlag_() { SR &= ~(1 << 0);}
    void clearZeroFlag_(){ SR &= ~(1 << 1);}
    void clearInterruptDisableFlag_() { SR &= ~(1 << 2);}
    void clearDecimalModeFlag_() { SR &= ~(1 << 3);}
    void clearOverflowFlag_() { SR &= ~(1 << 6);}
    void clearNegativeFlag_() { SR &= ~(1 << 7);}

    /* Addressing Modes */
    // Implicit
    void IMP() {
        effectiveAddr = 0;
    }

    // Immediate
    void IMM() {
        effectiveAddr = PC++;
    }

    // ZeroPage
    void ZPG() {
        uint8_t addr = bus->readByte(PC++);
        uint16_t base = 0x0000;
        effectiveAddr = base + addr;
    }

    // ZeroPage,X
    void ZPX() {
        uint8_t addr = bus->readByte(PC++);
        addr += X;
        uint16_t base = 0x0000;
        effectiveAddr = base + addr;
    }

    // ZeroPage,Y
    void ZPY() {
        uint8_t addr = bus->readByte(PC++);
        addr += Y;
        uint16_t base = 0x0000;
        effectiveAddr = base + addr;
    }

    // Absolute
    void ABS() {
        uint8_t lo = bus->readByte(PC++);
        uint8_t hi = bus->readByte(PC++);
        effectiveAddr = (hi << 8) | lo;
    }

    // Absolute,X
    void ABX() {
        uint8_t lo = bus->readByte(PC++);
        uint8_t hi = bus->readByte(PC++);
        uint16_t base = (hi << 8) | lo;
        effectiveAddr = base + X;

        if ((effectiveAddr & 0xFF00) != (base & 0xFF00))
            pageCrossed = true;
    }

    // Absolute,Y
    void ABY() {
        uint8_t lo = bus->readByte(PC++);
        uint8_t hi = bus->readByte(PC++);
        uint16_t base = (hi << 8) | lo;
        effectiveAddr = base + Y;

        if ((effectiveAddr & 0xFF00) != (base & 0xFF00))
            pageCrossed = true;
    }

    // Indexed-Indirect
    void IZX() {
        uint8_t base = bus->readByte(PC++);
        uint8_t addr = base + X;
        uint8_t lo = bus->readByte(addr);
        uint8_t hi = bus->readByte(static_cast<uint8_t>(addr + 1));
        effectiveAddr = (hi << 8) | lo;
    }

    // Indirect-Indexed
    void IZY() {
        uint8_t addr = bus->readByte(PC++);
        uint8_t lo = bus->readByte(addr);
        uint8_t hi = bus->readByte(static_cast<uint8_t>(addr + 1));
        uint16_t base = (hi << 8) | lo;
        effectiveAddr = base + Y;
        if ((effectiveAddr & 0xFF00) != (base & 0xFF00))
            pageCrossed = true;
    }

    /* Operations */
    // Load Accumulator
    void LDA() {
        A = bus->readByte(effectiveAddr);
        if (A & 0x80)
            setNegativeFlag_();
        else
            clearNegativeFlag_();

        if (A == 0x00)
            setZeroFlag_();
        else
            clearZeroFlag_();
    }

    // Load X Register
    void LDX() {
        X = bus->readByte(effectiveAddr);
        if (X & 0x80)
            setNegativeFlag_();
        else
            clearNegativeFlag_();

        if (X == 0x00)
            setZeroFlag_();
        else
            clearZeroFlag_();
    }

    // Load Y Register
    void LDY() {
        Y = bus->readByte(effectiveAddr);
        if (Y & 0x80)
            setNegativeFlag_();
        else
            clearNegativeFlag_();

        if (Y == 0x00)
            setZeroFlag_();
        else
            clearZeroFlag_();
    }

    // Decrement Memory
    void DEC() {
        uint8_t mem = bus->readByte(effectiveAddr);
        uint8_t dec = mem - 1;
        bus->writeByte(effectiveAddr, dec);

        if (dec & 0x80)
            setNegativeFlag_();
        else
            clearNegativeFlag_();

        if (dec == 0x00)
            setZeroFlag_();
        else
            clearZeroFlag_();
    }

    // Decrement X Register
    void DEX() {
        X -= 1;

        if (X & 0x80)
            setNegativeFlag_();
        else
            clearNegativeFlag_();

        if (X == 0x00)
            setZeroFlag_();
        else
            clearZeroFlag_();
    }

    // Decrement Y Register
    void DEY() {
        Y -= 1;

        if (Y & 0x80)
            setNegativeFlag_();
        else
            clearNegativeFlag_();

        if (Y == 0x00)
            setZeroFlag_();
        else
            clearZeroFlag_();
    }

    // Add with Carry
    void ADC() {
        uint8_t operand = bus->readByte(effectiveAddr);
        uint8_t previousA = A;
        uint16_t sum = previousA + operand + (SR & 0x01);
        uint8_t result = static_cast<uint8_t>(sum);
        A = result;

        if (sum != result)
            setCarryFlag_();
        else
            clearCarryFlag_();

        if ((operand & 0x80) == (previousA & 0x80)) {
            uint8_t previousSign = (operand & 0x80);
            if ((A & 0x80) != previousSign)
                setOverflowFlag_();
            else
                clearOverflowFlag_();
        } else
            clearOverflowFlag_();

        if (A & 0x80)
            setNegativeFlag_();
        else
            clearNegativeFlag_();

        if (A == 0x00)
            setZeroFlag_();
        else
            clearZeroFlag_();

    }
};


#endif //INC_6502_EMULATOR_CPU_H
