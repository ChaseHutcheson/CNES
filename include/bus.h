//
// Created by chasehutch on 11/2/26.
//

#ifndef INC_6502_EMULATOR_BUS_H
#define INC_6502_EMULATOR_BUS_H

#include <vector>
#include <array>
#include <cstdint>


class Bus {
public:
    virtual ~Bus() = default;
    virtual uint8_t readByte(uint16_t addr) = 0;
    virtual void writeByte(uint16_t addr, uint8_t data) = 0;
    virtual uint16_t readWord(uint16_t addr) = 0;
    virtual void writeWord(uint16_t addr, uint16_t data) = 0;
};

class MemoryBus : public Bus {
    std::array<uint8_t, 65536> mem{};

public:
    ~MemoryBus() override = default;
    uint8_t readByte(uint16_t addr) override;
    void writeByte(uint16_t addr, uint8_t data) override;
    uint16_t readWord(uint16_t addr) override;
    void writeWord(uint16_t addr, uint16_t data) override;
    void loadProgram(uint16_t addr, const std::vector<uint8_t> &program);
};


#endif //INC_6502_EMULATOR_BUS_H
