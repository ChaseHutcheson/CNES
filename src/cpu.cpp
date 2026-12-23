#include "cpu.h"
#include "bus.h"
#include <iostream>

CPU::CPU(Bus *mem) { this->bus = mem; }

void CPU::setCPUState(CPU::CPUState state) {
  PC = state.PCState;
  A = state.AState;
  X = state.XState;
  Y = state.YState;
  SR = state.SRState;
  SP = state.SPState;
}

void CPU::step() {
  uint8_t opcode = bus->readByte(PC++);
  Instruction instruction = table[opcode];
  if (instruction.operation == nullptr || instruction.addrMode == nullptr) {
    std::cerr << "Unimplemented opcode 0x" << std::hex << int(opcode)
              << " at PC 0x" << (PC - 1) << std::dec << '\n';
    halted = false;
    return;
  }
  (this->*instruction.addrMode)();
  (this->*instruction.operation)();
  cycleCount += instruction.cycles;
  if (pageCrossed == true && instruction.pageCrossing == true) {
    cycleCount += 1;
  }
  pageCrossed = false;
}

void CPU::run() {
  while (cycleCount < UINT16_MAX && !halted) {
    step();
  }
}

void CPU::reset() {
  cycleCount = 0;
  pageCrossed = false;
  setCPUState(CPUState{
      .PCState = 0x00,
      .AState = 0x00,
      .XState = 0x00,
      .YState = 0x00,
      .SRState = 0x00,
      .SPState = 0xFF,
  });
}

const CPU::Instruction CPU::table[256] = {
    /* 0x00 */ {"BRK", &CPU::IMP, &CPU::BRK, 7},
    /* 0x01 */ {"ORA", &CPU::IZX, &CPU::ORA, 6},
    /* 0x02 */ {},
    /* 0x03 */ {},
    /* 0x04 */ {"NOP", &CPU::ZPG, &CPU::NOP, 3}, // Illegal
    /* 0x05 */ {"ORA", &CPU::ZPG, &CPU::ORA, 3},
    /* 0x06 */ {"ASL", &CPU::ZPG, &CPU::ASL, 5},
    /* 0x07 */ {},
    /* 0x08 */ {"PHP", &CPU::IMP, &CPU::PHP, 3},
    /* 0x09 */ {"ORA", &CPU::IMM, &CPU::ORA, 2},
    /* 0x0A */ {"ASL", &CPU::ACC, &CPU::ASL, 2},
    /* 0x0B */ {},
    /* 0x0C */ {"NOP", &CPU::ABS, &CPU::NOP, 4}, // Illegal
    /* 0x0D */ {"ORA", &CPU::ABS, &CPU::ORA, 4},
    /* 0x0E */ {"ASL", &CPU::ABS, &CPU::ASL, 6},
    /* 0x0F */ {},
    /* 0x10 */ {"BPL", &CPU::REL, &CPU::BPL, 2},
    /* 0x11 */ {"ORA", &CPU::IZY, &CPU::ORA, 5, true},
    /* 0x12 */ {},
    /* 0x13 */ {},
    /* 0x14 */ {"NOP", &CPU::ZPX, &CPU::NOP, 4}, // Illegal
    /* 0x15 */ {"ORA", &CPU::ZPX, &CPU::ORA, 4},
    /* 0x16 */ {"ASL", &CPU::ZPX, &CPU::ASL, 6},
    /* 0x17 */ {},
    /* 0x18 */ {"CLC", &CPU::IMP, &CPU::CLC, 2},
    /* 0x19 */ {"ORA", &CPU::ABY, &CPU::ORA, 4, true},
    /* 0x1A */ {"NOP", &CPU::IMP, &CPU::NOP, 2}, // Illegal
    /* 0x1B */ {},
    /* 0x1C */ {"NOP", &CPU::ABX, &CPU::NOP, 4, true}, // Illegal
    /* 0x1D */ {"ORA", &CPU::ABX, &CPU::ORA, 4, true},
    /* 0x1E */ {"ASL", &CPU::ABX, &CPU::ASL, 7},
    /* 0x1F */ {},
    /* 0x20 */ {"JSR", &CPU::ABS, &CPU::JSR, 6},
    /* 0x21 */ {"AND", &CPU::IZX, &CPU::AND, 6},
    /* 0x22 */ {},
    /* 0x23 */ {},
    /* 0x24 */ {"BIT", &CPU::ZPG, &CPU::BIT, 3},
    /* 0x25 */ {"AND", &CPU::ZPG, &CPU::AND, 3},
    /* 0x26 */ {"ROL", &CPU::ZPG, &CPU::ROL, 5},
    /* 0x27 */ {},
    /* 0x28 */ {"PLP", &CPU::IMP, &CPU::PLP, 4},
    /* 0x29 */ {"AND", &CPU::IMM, &CPU::AND, 2},
    /* 0x2A */ {"ROL", &CPU::ACC, &CPU::ROL, 2},
    /* 0x2B */ {},
    /* 0x2C */ {"BIT", &CPU::ABS, &CPU::BIT, 4},
    /* 0x2D */ {"AND", &CPU::ABS, &CPU::AND, 4},
    /* 0x2E */ {"ROL", &CPU::ABS, &CPU::ROL, 6},
    /* 0x2F */ {},
    /* 0x30 */ {"BMI", &CPU::REL, &CPU::BMI, 2},
    /* 0x31 */ {"AND", &CPU::IZY, &CPU::AND, 5, true},
    /* 0x32 */ {},
    /* 0x33 */ {},
    /* 0x34 */ {"NOP", &CPU::ZPX, &CPU::NOP, 4}, // Illegal
    /* 0x35 */ {"AND", &CPU::ZPX, &CPU::AND, 4},
    /* 0x36 */ {"ROL", &CPU::ZPX, &CPU::ROL, 6},
    /* 0x37 */ {},
    /* 0x38 */ {"SEC", &CPU::IMP, &CPU::SEC, 2},
    /* 0x39 */ {"AND", &CPU::ABY, &CPU::AND, 4, true},
    /* 0x3A */ {"NOP", &CPU::IMP, &CPU::NOP, 2}, // Illegal
    /* 0x3B */ {},
    /* 0x3C */ {"NOP", &CPU::ABX, &CPU::NOP, 4, true}, // Illegal
    /* 0x3D */ {"AND", &CPU::ABX, &CPU::AND, 4, true},
    /* 0x3E */ {"ROL", &CPU::ABX, &CPU::ROL, 7},
    /* 0x3F */ {},
    /* 0x40 */ {"RTI", &CPU::IMP, &CPU::RTI, 6},
    /* 0x41 */ {"EOR", &CPU::IZX, &CPU::EOR, 6},
    /* 0x42 */ {},
    /* 0x43 */ {},
    /* 0x44 */ {"NOP", &CPU::ZPG, &CPU::NOP, 3}, // Illegal
    /* 0x45 */ {"EOR", &CPU::ZPG, &CPU::EOR, 3},
    /* 0x46 */ {"LSR", &CPU::ZPG, &CPU::LSR, 5},
    /* 0x47 */ {},
    /* 0x48 */ {"PHA", &CPU::IMP, &CPU::PHA, 3},
    /* 0x49 */ {"EOR", &CPU::IMM, &CPU::EOR, 2},
    /* 0x4A */ {"LSR", &CPU::ACC, &CPU::LSR, 2},
    /* 0x4B */ {},
    /* 0x4C */ {"JMP", &CPU::ABS, &CPU::JMP, 3},
    /* 0x4D */ {"EOR", &CPU::ABS, &CPU::EOR, 4},
    /* 0x4E */ {"LSR", &CPU::ABS, &CPU::LSR, 6},
    /* 0x4F */ {},
    /* 0x50 */ {"BVC", &CPU::REL, &CPU::BVC, 2},
    /* 0x51 */ {"EOR", &CPU::IZY, &CPU::EOR, 5, true},
    /* 0x52 */ {},
    /* 0x53 */ {},
    /* 0x54 */ {"NOP", &CPU::ZPX, &CPU::NOP, 4}, // Illegal
    /* 0x55 */ {"EOR", &CPU::ZPX, &CPU::EOR, 4},
    /* 0x56 */ {"LSR", &CPU::ZPX, &CPU::LSR, 6},
    /* 0x57 */ {},
    /* 0x58 */ {"CLI", &CPU::IMP, &CPU::CLI, 2},
    /* 0x59 */ {"EOR", &CPU::ABY, &CPU::EOR, 4, true},
    /* 0x5A */ {"NOP", &CPU::IMP, &CPU::NOP, 2}, // Illegal
    /* 0x5B */ {},
    /* 0x5C */ {"NOP", &CPU::ABX, &CPU::NOP, 4, true}, // Illegal
    /* 0x5D */ {"EOR", &CPU::ABX, &CPU::EOR, 4, true},
    /* 0x5E */ {"LSR", &CPU::ABX, &CPU::LSR, 7},
    /* 0x5F */ {},
    /* 0x60 */ {"RTS", &CPU::IMP, &CPU::RTS, 6},
    /* 0x61 */ {"ADC", &CPU::IZX, &CPU::ADC, 6},
    /* 0x62 */ {},
    /* 0x63 */ {},
    /* 0x64 */ {"NOP", &CPU::ZPG, &CPU::NOP, 3}, // Illegal
    /* 0x65 */ {"ADC", &CPU::ZPG, &CPU::ADC, 3},
    /* 0x66 */ {"ROR", &CPU::ZPG, &CPU::ROR, 5},
    /* 0x67 */ {},
    /* 0x68 */ {"PLA", &CPU::IMP, &CPU::PLA, 4},
    /* 0x69 */ {"ADC", &CPU::IMM, &CPU::ADC, 2},
    /* 0x6A */ {"ROR", &CPU::ACC, &CPU::ROR, 2},
    /* 0x6B */ {},
    /* 0x6C */ {"JMP", &CPU::IND, &CPU::JMP, 5},
    /* 0x6D */ {"ADC", &CPU::ABS, &CPU::ADC, 4},
    /* 0x6E */ {"ROR", &CPU::ABS, &CPU::ROR, 6},
    /* 0x6F */ {},
    /* 0x70 */ {"BVS", &CPU::REL, &CPU::BVS, 2},
    /* 0x71 */ {"ADC", &CPU::IZY, &CPU::ADC, 5, true},
    /* 0x72 */ {},
    /* 0x73 */ {},
    /* 0x74 */ {"NOP", &CPU::ZPX, &CPU::NOP, 4}, // Illegal
    /* 0x75 */ {"ADC", &CPU::ZPX, &CPU::ADC, 4},
    /* 0x76 */ {"ROR", &CPU::ZPX, &CPU::ROR, 6},
    /* 0x77 */ {},
    /* 0x78 */ {"SEI", &CPU::IMP, &CPU::SEI, 2},
    /* 0x79 */ {"ADC", &CPU::ABY, &CPU::ADC, 4, true},
    /* 0x7A */ {"NOP", &CPU::IMP, &CPU::NOP, 2}, // Illegal
    /* 0x7B */ {},
    /* 0x7C */ {"NOP", &CPU::ABX, &CPU::NOP, 4, true}, // Illegal
    /* 0x7D */ {"ADC", &CPU::ABX, &CPU::ADC, 4, true},
    /* 0x7E */ {"ROR", &CPU::ABX, &CPU::ROR, 7},
    /* 0x7F */ {},
    /* 0x80 */ {"NOP", &CPU::IMM, &CPU::NOP, 2}, // Illegal
    /* 0x81 */ {"STA", &CPU::IZX, &CPU::STA, 6},
    /* 0x82 */ {"NOP", &CPU::IMM, &CPU::NOP, 2}, // Illegal
    /* 0x83 */ {"SAX", &CPU::IZX, &CPU::SAX, 6}, // Illegal
    /* 0x84 */ {"STY", &CPU::ZPG, &CPU::STY, 3},
    /* 0x85 */ {"STA", &CPU::ZPG, &CPU::STA, 3},
    /* 0x86 */ {"STX", &CPU::ZPG, &CPU::STX, 3},
    /* 0x87 */ {"SAX", &CPU::ZPG, &CPU::SAX, 3}, // Illegal
    /* 0x88 */ {"DEY", &CPU::IMP, &CPU::DEY, 2},
    /* 0x89 */ {"NOP", &CPU::IMM, &CPU::NOP, 2}, // Illegal
    /* 0x8A */ {"TXA", &CPU::IMP, &CPU::TXA, 2},
    /* 0x8B */ {},
    /* 0x8C */ {"STY", &CPU::ABS, &CPU::STY, 4},
    /* 0x8D */ {"STA", &CPU::ABS, &CPU::STA, 4},
    /* 0x8E */ {"STX", &CPU::ABS, &CPU::STX, 4},
    /* 0x8F */ {"SAX", &CPU::ABS, &CPU::SAX, 4}, // Illegal
    /* 0x90 */ {"BCC", &CPU::REL, &CPU::BCC, 2},
    /* 0x91 */ {"STA", &CPU::IZY, &CPU::STA, 6},
    /* 0x92 */ {},
    /* 0x93 */ {},
    /* 0x94 */ {"STY", &CPU::ZPX, &CPU::STY, 4},
    /* 0x95 */ {"STA", &CPU::ZPX, &CPU::STA, 4},
    /* 0x96 */ {"STX", &CPU::ZPY, &CPU::STX, 4},
    /* 0x97 */ {"SAX", &CPU::ZPY, &CPU::SAX, 4}, // Illegal
    /* 0x98 */ {"TYA", &CPU::IMP, &CPU::TYA, 2},
    /* 0x99 */ {"STA", &CPU::ABY, &CPU::STA, 5},
    /* 0x9A */ {"TXS", &CPU::IMP, &CPU::TXS, 2},
    /* 0x9B */ {},
    /* 0x9C */ {},
    /* 0x9D */ {"STA", &CPU::ABX, &CPU::STA, 5},
    /* 0x9E */ {},
    /* 0x9F */ {},
    /* 0xA0 */ {"LDY", &CPU::IMM, &CPU::LDY, 2},
    /* 0xA1 */ {"LDA", &CPU::IZX, &CPU::LDA, 6},
    /* 0xA2 */ {"LDX", &CPU::IMM, &CPU::LDX, 2},
    /* 0xA3 */ {"LAX", &CPU::IZX, &CPU::LAX, 6}, // Illegal
    /* 0xA4 */ {"LDY", &CPU::ZPG, &CPU::LDY, 3},
    /* 0xA5 */ {"LDA", &CPU::ZPG, &CPU::LDA, 3},
    /* 0xA6 */ {"LDA", &CPU::ZPG, &CPU::LDX, 3},
    /* 0xA7 */ {"LAX", &CPU::ZPG, &CPU::LAX, 3}, // Illegal
    /* 0xA8 */ {"TAY", &CPU::IMP, &CPU::TAY, 2},
    /* 0xA9 */ {"LDA", &CPU::IMM, &CPU::LDA, 2},
    /* 0xAA */ {"TAX", &CPU::IMP, &CPU::TAX, 2},
    /* 0xAB */ {},
    /* 0xAC */ {"LDY", &CPU::ABS, &CPU::LDY, 4},
    /* 0xAD */ {"LDA", &CPU::ABS, &CPU::LDA, 4},
    /* 0xAE */ {"LDX", &CPU::ABS, &CPU::LDX, 4},
    /* 0xAF */ {"LAX", &CPU::ABS, &CPU::LAX, 4}, // Illegal
    /* 0xB0 */ {"BCS", &CPU::REL, &CPU::BCS, 2},
    /* 0xB1 */ {"LDA", &CPU::IZY, &CPU::LDA, 5, true},
    /* 0xB2 */ {},
    /* 0xB3 */ {"LAX", &CPU::IZY, &CPU::LAX, 5, true}, // Illegal
    /* 0xB4 */ {"LDY", &CPU::ZPX, &CPU::LDY, 4},
    /* 0xB5 */ {"LDA", &CPU::ZPX, &CPU::LDA, 4},
    /* 0xB6 */ {"LDX", &CPU::ZPY, &CPU::LDX, 4},
    /* 0xB7 */ {"LAX", &CPU::ZPY, &CPU::LAX, 4}, // Illegal
    /* 0xB8 */ {"CLV", &CPU::IMP, &CPU::CLV, 2},
    /* 0xB9 */ {"LDA", &CPU::ABY, &CPU::LDA, 4, true},
    /* 0xBA */ {"TSX", &CPU::IMP, &CPU::TSX, 2},
    /* 0xBB */ {},
    /* 0xBC */ {"LDY", &CPU::ABX, &CPU::LDY, 4, true},
    /* 0xBD */ {"LDA", &CPU::ABX, &CPU::LDA, 4, true},
    /* 0xBE */ {"LDX", &CPU::ABY, &CPU::LDX, 4, true},
    /* 0xBF */ {"LAX", &CPU::ABY, &CPU::LAX, 4, true}, // Illegal
    /* 0xC0 */ {"CPY", &CPU::IMM, &CPU::CPY, 2},
    /* 0xC1 */ {"CMP", &CPU::IZX, &CPU::CMP, 6},
    /* 0xC2 */ {"NOP", &CPU::IMM, &CPU::NOP, 2}, // Illegal
    /* 0xC3 */ {},
    /* 0xC4 */ {"CPY", &CPU::ZPG, &CPU::CPY, 3},
    /* 0xC5 */ {"CMP", &CPU::ZPG, &CPU::CMP, 3},
    /* 0xC6 */ {"DEC", &CPU::ZPG, &CPU::DEC, 5},
    /* 0xC7 */ {},
    /* 0xC8 */ {"INY", &CPU::IMP, &CPU::INY, 2},
    /* 0xC9 */ {"CMP", &CPU::IMM, &CPU::CMP, 2},
    /* 0xCA */ {"DEX", &CPU::IMP, &CPU::DEX, 2},
    /* 0xCB */ {},
    /* 0xCC */ {"CPY", &CPU::ABS, &CPU::CPY, 4},
    /* 0xCD */ {"CMP", &CPU::ABS, &CPU::CMP, 4},
    /* 0xCE */ {"DEC", &CPU::ABS, &CPU::DEC, 6},
    /* 0xCF */ {},
    /* 0xD0 */ {"BNE", &CPU::REL, &CPU::BNE, 2},
    /* 0xD1 */ {"CMP", &CPU::IZY, &CPU::CMP, 5, true},
    /* 0xD2 */ {},
    /* 0xD3 */ {},
    /* 0xD4 */ {"NOP", &CPU::ZPX, &CPU::NOP, 4}, // Illegal
    /* 0xD5 */ {"CMP", &CPU::ZPX, &CPU::CMP, 4},
    /* 0xD6 */ {"DEC", &CPU::ZPX, &CPU::DEC, 6},
    /* 0xD7 */ {},
    /* 0xD8 */ {"CLD", &CPU::IMP, &CPU::CLD, 2},
    /* 0xD9 */ {"CMP", &CPU::ABY, &CPU::CMP, 4, true},
    /* 0xDA */ {"NOP", &CPU::IMP, &CPU::NOP, 2}, // Illegal
    /* 0xDB */ {},
    /* 0xDC */ {"NOP", &CPU::ABX, &CPU::NOP, 4, true}, // Illegal
    /* 0xDD */ {"CMP", &CPU::ABX, &CPU::CMP, 4, true},
    /* 0xDE */ {"DEC", &CPU::ABX, &CPU::DEC, 7},
    /* 0xDF */ {},
    /* 0xE0 */ {"CPX", &CPU::IMM, &CPU::CPX, 2},
    /* 0xE1 */ {"SBC", &CPU::IZX, &CPU::SBC, 6},
    /* 0xE2 */ {"NOP", &CPU::IMM, &CPU::NOP, 2}, // Illegal
    /* 0xE3 */ {},
    /* 0xE4 */ {"CPX", &CPU::ZPG, &CPU::CPX, 3},
    /* 0xE5 */ {"SBC", &CPU::ZPG, &CPU::SBC, 3},
    /* 0xE6 */ {"INC", &CPU::ZPG, &CPU::INC, 5},
    /* 0xE7 */ {},
    /* 0xE8 */ {"INX", &CPU::IMP, &CPU::INX, 2},
    /* 0xE9 */ {"SBC", &CPU::IMM, &CPU::SBC, 2},
    /* 0xEA */ {"NOP", &CPU::IMP, &CPU::NOP, 2},
    /* 0xEB */ {"SBC", &CPU::IMM, &CPU::SBC, 2}, // Illegal
    /* 0xEC */ {"CPX", &CPU::ABS, &CPU::CPX, 4},
    /* 0xED */ {"SBC", &CPU::ABS, &CPU::SBC, 4},
    /* 0xEE */ {"INC", &CPU::ABS, &CPU::INC, 6},
    /* 0xEF */ {},
    /* 0xF0 */ {"BEQ", &CPU::REL, &CPU::BEQ, 2},
    /* 0xF1 */ {"SBC", &CPU::IZY, &CPU::SBC, 5, true},
    /* 0xF2 */ {},
    /* 0xF3 */ {},
    /* 0xF4 */ {"NOP", &CPU::ZPX, &CPU::NOP, 4}, // Illegal
    /* 0xF5 */ {"SBC", &CPU::ZPX, &CPU::SBC, 4},
    /* 0xF6 */ {"INC", &CPU::ZPX, &CPU::INC, 6},
    /* 0xF7 */ {},
    /* 0xF8 */ {"SED", &CPU::IMP, &CPU::SED, 2},
    /* 0xF9 */ {"SBC", &CPU::ABY, &CPU::SBC, 4, true},
    /* 0xFA */ {"NOP", &CPU::IMP, &CPU::NOP, 2}, // Illegal
    /* 0xFB */ {},
    /* 0xFC */ {"NOP", &CPU::ABX, &CPU::NOP, 4, true}, // Illegal
    /* 0xFD */ {"SBC", &CPU::ABX, &CPU::SBC, 4, true},
    /* 0xFE */ {"INC", &CPU::ABX, &CPU::INC, 7},
    /* 0xFF */ {},
};
