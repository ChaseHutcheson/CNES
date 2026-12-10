#include "bus.h"
#include <cstdint>

uint8_t MemoryBus::readByte(uint16_t addr) {
    return mem[addr];
}

void MemoryBus::writeByte(uint16_t addr, uint8_t data) {
    mem[addr] = data;
}
uint16_t MemoryBus::readWord(uint16_t addr) {
    return mem[addr] | mem[addr + 1] << 8;
}
void MemoryBus::writeWord(uint16_t addr, uint16_t data) {
    mem[addr] = static_cast<uint8_t>(data);
    mem[addr + 1] = static_cast<uint8_t>(data >> 8);
}

void MemoryBus::loadProgram(uint16_t addr, const std::vector<uint8_t> &program) {
    size_t index = 0;
    for (const auto& data : program) {
        mem[static_cast<uint16_t>(addr + index)] = data;
        index++;
    }
}