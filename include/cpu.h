//
// Created by chasehutch on 11/2/26.
//

#ifndef INC_6502_EMULATOR_CPU_H
#define INC_6502_EMULATOR_CPU_H

#include "bus.h"
#include <cstdint>
#include <iostream>

class CPU
{
   public:
    CPU(Bus* mem);

    // Runtime
    size_t cycleCount = 0;
    bool pageCrossed = false;
    uint16_t effectiveAddr;
    bool halted = false;

    void step();
    void run();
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
    uint16_t getProgramCounter() const { return PC; };
    uint8_t getAccumulator() const { return A; };
    uint8_t getXRegister() const { return X; };
    uint8_t getYRegister() const { return Y; };
    uint8_t getStatusRegister() const { return SR; };
    uint8_t getStackPointer() const { return SP; };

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

    // State
    bool accumulatorMode = false;

    void setZNFlags_(uint8_t value) {
        // Set Zero Flag
        if (value == 0x00) {
            SR |= (1 << 1);
        } else {
            SR &= ~(1 << 1);
        }

        // Set Negative Flag
        if (value & 0x80) {
            SR |= (1 << 7);
        } else {
            SR &= ~(1 << 7);
        }
    }

    void setCarryFlag_() { SR |= (1 << 0);}
    void setZeroFlag_() { SR |= (1 << 1);}
    void setInterruptDisableFlag_() { SR |= (1 << 2);}
    void setDecimalModeFlag_() { SR |= (1 << 3);}
    void setBit4() { SR |= (1 << 4);}
    void setBit5() { SR |= (1 << 5);}
    void setOverflowFlag_() { SR |= (1 << 6);}
    void setNegativeFlag_() { SR |= (1 << 7);}

    void clearCarryFlag_() { SR &= ~(1 << 0);}
    void clearZeroFlag_() { SR &= ~(1 << 1);}
    void clearInterruptDisableFlag_() { SR &= ~(1 << 2);}
    void clearDecimalModeFlag_() { SR &= ~(1 << 3);}
    void clearBit4() { SR &= ~(1 << 4);}
    void clearBit5() { SR &= ~(1 << 5);}
    void clearOverflowFlag_() { SR &= ~(1 << 6);}
    void clearNegativeFlag_() { SR &= ~(1 << 7);}

    void pushStack(uint8_t byte) {
        bus->writeByte(0x0100 + SP, byte);
        SP--;
    }

    uint8_t popStack() {
        SP++;
        return bus->readByte(0x0100 + SP);
    }

    /**************************
     *    ADDRESSING MODES    *
     **************************/
    // Implicit
    void IMP() {
        effectiveAddr = 0;
    }

    // Accumulator
    void ACC() {
        accumulatorMode = true;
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

    // Relative
    void REL() {
        int8_t offset = bus->readByte(PC++);
        effectiveAddr = PC + offset;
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

    // Indirect
    void IND() {
        uint8_t lo = bus->readByte(PC++);
        uint8_t hi = bus->readByte(PC++);
        uint8_t baseLO = bus->readByte((hi << 8) | lo);
        uint8_t baseHI = bus->readByte((hi << 8) | static_cast<uint8_t>(lo + 1));
        effectiveAddr = baseHI << 8 | baseLO;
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


    /**********************
     *    INSTRUCTIONS    *
     **********************/
    // Load and Store Operations
    void LDA() {
        A = bus->readByte(effectiveAddr);
        setZNFlags_(A);
    }

    void LDX() {
        X = bus->readByte(effectiveAddr);
        setZNFlags_(X);
    }

    void LDY() {
        Y = bus->readByte(effectiveAddr);
        setZNFlags_(Y);
    }

    void STA() {
        bus->writeByte(effectiveAddr, A);
    }

    void STX() {
        bus->writeByte(effectiveAddr, X);
    }

    void STY() {
        bus->writeByte(effectiveAddr, Y);
    }


    // Register Transfers
    void TAX() {
        X = A;
        setZNFlags_(X);
    }

    void TAY() {
        Y = A;
        setZNFlags_(Y);
    }

    void TXA() {
        A = X;
        setZNFlags_(A);
    }

    void TYA() {
        A = Y;
        setZNFlags_(A);
    }


    // Stack Operations
    void TSX() {
        X = SP;
        setZNFlags_(X);
    }

    void TXS() {
        SP = X;
    }

    void PHA() {
        pushStack(A);
    }

    void PHP() {
        uint8_t statusCopy = SR;
        statusCopy |= (1 << 4);
        statusCopy |= (1 << 5);
        pushStack(statusCopy);
    }

    void PLA() {
        A = popStack();
        setZNFlags_(A);
    }

    void PLP() {
        uint8_t pulled = popStack();
        SR = (pulled & 0xCF) | (SR & 0x30);
    }


    // Logical
    void AND() {
        A = bus->readByte(effectiveAddr) & A;
        setZNFlags_(A);
    }

    void EOR() {
        A = A ^ bus->readByte(effectiveAddr);
        setZNFlags_(A);
    }

    void ORA() {
        A = A | bus->readByte(effectiveAddr);
        setZNFlags_(A);
    }

    void BIT() {
        uint8_t operand = bus->readByte(effectiveAddr);
        uint8_t result = A & operand;

        setZNFlags_(result);
        SR = ((SR & ~(1 << 6)) | (operand & (1 << 6)));
        SR = ((SR & ~(1 << 7)) | (operand & (1 << 7)));
    }


    // Arithmetic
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

        setZNFlags_(A);
    }

    void SBC() {
        uint8_t operand = bus->readByte(effectiveAddr);
        uint8_t previousA = A;
        uint16_t diff = previousA - operand - ((SR & 0x01) ? 0 : 1);
        uint8_t result = static_cast<uint8_t>(diff);
        A = result;

        if (diff == result)
            setCarryFlag_();
        else
            clearCarryFlag_();

        if ((operand & 0x80) != (previousA & 0x80)) {
            uint8_t previousSign = (operand & 0x80);
            if ((A & 0x80) == previousSign)
                setOverflowFlag_();
            else
                clearOverflowFlag_();
        } else
            clearOverflowFlag_();

        setZNFlags_(A);
    }

    void CMP() {
        uint8_t operand = bus->readByte(effectiveAddr);
        uint8_t result = A - operand;

        if (A >= operand)
            setCarryFlag_();
        else
            clearCarryFlag_();

        if (A == operand)
            setZeroFlag_();
        else
            clearZeroFlag_();

        if (result >> 7)
            setNegativeFlag_();
        else
            clearNegativeFlag_();
    }

    void CPX() {
        uint8_t operand = bus->readByte(effectiveAddr);
        uint8_t result = X - operand;

        if (X >= operand)
            setCarryFlag_();
        else
            clearCarryFlag_();

        if (X == operand)
            setZeroFlag_();
        else
            clearZeroFlag_();

        if (result >> 7)
            setNegativeFlag_();
        else
            clearNegativeFlag_();
    }

    void CPY() {
        uint8_t operand = bus->readByte(effectiveAddr);
        uint8_t result = Y - operand;

        if (Y >= operand)
            setCarryFlag_();
        else
            clearCarryFlag_();

        if (Y == operand)
            setZeroFlag_();
        else
            clearZeroFlag_();

        if (result >> 7)
            setNegativeFlag_();
        else
            clearNegativeFlag_();
    }

    // Increments and Decrements
    void INC() {
        uint8_t mem = bus->readByte(effectiveAddr);
        uint8_t dec = mem + 1;

        bus->writeByte(effectiveAddr, dec);
        setZNFlags_(dec);
    }

    void INX() {
        X += 1;
        setZNFlags_(X);
    }

    void INY() {
        Y += 1;
        setZNFlags_(Y);
    }

    void DEC() {
        uint8_t mem = bus->readByte(effectiveAddr);
        uint8_t dec = mem - 1;

        bus->writeByte(effectiveAddr, dec);
        setZNFlags_(dec);
    }

    void DEX() {
        X -= 1;
        setZNFlags_(X);
    }

    void DEY() {
        Y -= 1;
        setZNFlags_(Y);
    }


    // Shifts
    void ASL() {
        bool carry = false;
        if (accumulatorMode) {
            if ((A & 0x80) >> 7) {
                carry = true;
            }
            A = A << 1;
            setZNFlags_(A);
            accumulatorMode = false;
        } else {
            uint8_t operand = bus->readByte(effectiveAddr);
            if ((operand & 0x80) >> 7) {
                carry = true;
            }

            uint8_t result = operand << 1;
            bus->writeByte(effectiveAddr, result);
            setZNFlags_(result);
        }

        clearCarryFlag_();
        if (carry)
            setCarryFlag_();
    }

    void LSR() {
        bool carry = false;
        if (accumulatorMode) {
            if (A & 0x01) {
                carry = true;
            }
            A = A >> 1;
            setZNFlags_(A);
            accumulatorMode = false;
        } else {
            uint8_t operand = bus->readByte(effectiveAddr);
            if (operand & 0x01) {
                carry = true;
            }

            uint8_t result = operand >> 1;
            bus->writeByte(effectiveAddr, result);
            setZNFlags_(result);
        }

        clearCarryFlag_();
        if (carry)
            setCarryFlag_();
    }

    void ROL() {
        uint8_t oldCarry = (SR & 0x01);
        bool carry = false;
        if (accumulatorMode) {
            if (A & 0x80) {
                carry = true;
            }
            A = (A << 1) | oldCarry;
            setZNFlags_(A);
            accumulatorMode = false;
        } else {
            uint8_t operand = bus->readByte(effectiveAddr);
            if (operand & 0x80) {
                carry = true;
            }

            uint8_t result = (operand << 1) | oldCarry;
            bus->writeByte(effectiveAddr, result);
            setZNFlags_(result);
        }

        clearCarryFlag_();
        if (carry)
            setCarryFlag_();
    }

    void ROR() {
        uint8_t oldCarry = (SR & 0x01);
        bool carry = false;
        if (accumulatorMode) {
            if (A & 0x01) {
                carry = true;
            }
            A = (oldCarry << 7) | (A >> 1);
            setZNFlags_(A);
            accumulatorMode = false;
        } else {
            uint8_t operand = bus->readByte(effectiveAddr);
            if (operand & 0x01) {
                carry = true;
            }

            uint8_t result = (oldCarry << 7) | (operand >> 1);
            bus->writeByte(effectiveAddr, result);
            setZNFlags_(result);
        }

        clearCarryFlag_();
        if (carry)
            setCarryFlag_();
    }


    // Jumps and Calls
    void JMP() {
        PC = effectiveAddr;
    }

    void JSR() {
        pushStack(static_cast<uint8_t>((PC - 1) >> 8));
        pushStack(static_cast<uint8_t>(PC - 1));
        PC = effectiveAddr;
    }

    void RTS() {
        uint8_t lo = popStack();
        uint8_t hi = popStack();
        PC = (hi << 8 | lo) + 1;
    }


    // Branches
    void BCC() {
        if ((SR & (1 << 0)) == 0) {
            cycleCount++;

            if ((effectiveAddr & 0xFF00) != (PC & 0xFF00)) {
                cycleCount++;
                pageCrossed = true;
            }

            PC = effectiveAddr;
        }
    }

    void BCS() {
        if (SR & (1 << 0)) {
            cycleCount++;

            if ((effectiveAddr & 0xFF00) != (PC & 0xFF00)) {
                cycleCount++;
                pageCrossed = true;
            }

            PC = effectiveAddr;
        }
    }

    void BEQ() {
        if (SR & (1 << 1)) {
            cycleCount++;

            if ((effectiveAddr & 0xFF00) != (PC & 0xFF00)) {
                cycleCount++;
                pageCrossed = true;
            }

            PC = effectiveAddr;
        }
    }

    void BMI() {
        if ((SR & (1 << 7))) {
            cycleCount++;

            if ((effectiveAddr & 0xFF00) != (PC & 0xFF00)) {
                cycleCount++;
                pageCrossed = true;
            }

            PC = effectiveAddr;
        }
    }

    void BNE() {
        if ((SR & (1 << 1)) == 0) {
            cycleCount++;

            if ((effectiveAddr & 0xFF00) != (PC & 0xFF00)) {
                cycleCount++;
                pageCrossed = true;
            }

            PC = effectiveAddr;
        }
    }

    void BPL() {
        if ((SR & (1 << 7)) == 0) {
            cycleCount++;

            if ((effectiveAddr & 0xFF00) != (PC & 0xFF00)) {
                cycleCount++;
                pageCrossed = true;
            }

            PC = effectiveAddr;
        }
    }

    void BVC() {
        if ((SR & (1 << 6)) == 0) {
            cycleCount++;

            if ((effectiveAddr & 0xFF00) != (PC & 0xFF00)) {
                cycleCount++;
                pageCrossed = true;
            }

            PC = effectiveAddr;
        }
    }

    void BVS() {
        if ((SR & (1 << 6))) {
            cycleCount++;

            if ((effectiveAddr & 0xFF00) != (PC & 0xFF00)) {
                cycleCount++;
                pageCrossed = true;
            }

            PC = effectiveAddr;
        }
    }


    // Status Flag Changes
    void CLC() {
        clearCarryFlag_();
    }

    void CLD() {
        clearDecimalModeFlag_();
    }

    void CLI() {
        clearInterruptDisableFlag_();
    }

    void CLV() {
        clearOverflowFlag_();
    }

    void SEC() {
        setCarryFlag_();
    }

    void SED() {
        setDecimalModeFlag_();
    }

    void SEI() {
        setInterruptDisableFlag_();
    }


    // System Functions
    void BRK() {
        pushStack(static_cast<uint8_t>((PC + 1) >> 8));
        pushStack(static_cast<uint8_t>(PC + 1));
        pushStack(SR | 0x30);
        setInterruptDisableFlag_();
        uint8_t pcLO = bus->readByte(0xFFFE);
        uint8_t pcHI = bus->readByte(0xFFFF);
        PC = pcHI << 8 | pcLO;
    }

    void NOP() {
    }

    void RTI() {
        uint8_t newStatus = popStack();
        uint8_t pcLO = popStack();
        uint8_t pcHI = popStack();

        SR = (newStatus & ~0x30) | (SR & 0x30);
        PC = (pcHI << 8) | pcLO;
    }

    /******************************
     *    ILLEGAL INSTRUCTIONS    *
     ******************************/

    

};


#endif //INC_6502_EMULATOR_CPU_H
