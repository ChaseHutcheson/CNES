//
// Created by Chase on 12/9/2026.
//
#include "cpu.h"
#include <fstream>
#include <iostream>
#include <iomanip>
#include <nlohmann/json.hpp>
using nlohmann::json;

int main(int argc, char**argv) {
    MemoryBus memory;
    CPU cpu(&memory);

    if (argc > 1) {
        for (int opcodeIndex = 0; opcodeIndex < argc - 1; opcodeIndex++) {
            std::stringstream stream;
            stream << std::hex << std::setw(2) << std::setfill('0') << argv[opcodeIndex + 1];
            std::string testFile( stream.str().append(".json") );
            std::string testPath = "C:\\Users\\Chase\\Downloads\\65x02-main\\65x02-main\\nes6502\\v1\\";

            std::ifstream jFile(testPath.append(testFile));
            json tests = json::parse(jFile);

            for (const json& test : tests) {
                auto name = test.at("name");
                std::cout << "Beginning Test " << name <<  std::endl;

                // Set CPU state
                json testState = test.at("initial");
                CPU::CPUState cpuState = {
                    .PCState = testState.at("pc"),
                    .AState = testState.at("a"),
                    .XState = testState.at("x"),
                    .YState = testState.at("y"),
                    .SRState = testState.at("p"),
                    .SPState = testState.at("s"),
                };
                cpu.setCPUState(cpuState);

                // Load test program
                json initRam = test.at("initial").at("ram");
                for (const json& element : initRam) {
                    uint16_t addr = element.at(0);
                    uint16_t byte = element.at(1);
                    memory.writeByte(addr, byte);
                }

                cpu.step();

                json final = test.at("final");

                // Big ugly result checker
                if (cpu.getProgramCounter() != static_cast<int>(final.at("pc"))) {
                    std::cout << "Program Counter \""
                    << std::hex << std::setfill('0')
                    << "0x" << std::setw(2) << static_cast<int>(cpu.getProgramCounter())
                    << "\" doesn't match expected value \""
                    << "0x" << std::setw(2) << static_cast<int>(final.at("pc"))
                    << "\"!" <<  std::endl;
                    return 1;
                }
                if (cpu.getAccumulator() != static_cast<int>(final.at("a"))) {
                    std::cout << "Accumulator \""
                    << std::hex << std::setfill('0')
                    << "0x" << std::setw(2) << static_cast<int>(cpu.getAccumulator())
                    << "\" doesn't match expected value \""
                    << "0x" << std::setw(2) << static_cast<int>(final.at("a"))
                    << "\"!" <<  std::endl;
                    return 1;
                }
                if (cpu.getXRegister() != static_cast<int>(final.at("x"))) {
                    std::cout << "X Register \""
                    << std::hex << std::setfill('0')
                    << "0x" << std::setw(2) << static_cast<int>(cpu.getXRegister())
                    << "\" doesn't match expected value \""
                    << "0x" << std::setw(2) << static_cast<int>(final.at("x"))
                    << "\"!" <<  std::endl;
                    return 1;
                }
                if (cpu.getYRegister() != static_cast<int>(final.at("y"))) {
                    std::cout << "Y Register \""
                    << std::hex << std::setfill('0')
                    << "0x" << std::setw(2) << static_cast<int>(cpu.getYRegister())
                    << "\" doesn't match expected value \""
                    << "0x" << std::setw(2) << static_cast<int>(final.at("y"))
                    << "\"!" <<  std::endl;
                    return 1;
                }
                if (cpu.getStatusRegister() != static_cast<int>(final.at("p"))) {
                    std::cout << "Status Register \""
                    << std::hex << std::setfill('0')
                    << "0x" << std::setw(2) << static_cast<int>(cpu.getStatusRegister())
                    << "\" doesn't match expected value \""
                    << "0x" << std::setw(2) << static_cast<int>(final.at("p"))
                    << "\"!" <<  std::endl;
                    return 1;
                }
                if (cpu.getStackPointer() != static_cast<int>(final.at("s"))) {
                    std::cout << "Stack Pointer \""
                    << std::hex << std::setfill('0')
                    << "0x" << std::setw(2) << static_cast<int>(cpu.getStackPointer())
                    << "\" doesn't match expected value \""
                    << "0x" << std::setw(2) << static_cast<int>(final.at("s"))
                    << "\"!" <<  std::endl;
                    return 1;
                }
                if (cpu.cycleCount != test.at("cycles").size()) {
                    std::cout << "Cycle Count \""
                    << static_cast<int>(cpu.cycleCount)
                    << "\" doesn't match expected value \""
                    << static_cast<int>(test.at("cycles").size())
                    << "\"!" <<  std::endl;
                    return 1;
                }

                json finalRam = final.at("ram");
                for (const json& element : finalRam) {
                    uint16_t addr = element.at(0);
                    uint8_t byte = element.at(1);

                    if (memory.readByte(addr) != byte) {
                        std::cout << "Memory Register \""
                        << static_cast<int>(addr) << " = "
                        << std::hex << std::setfill('0')
                        << "0x" << std::setw(2) << static_cast<int>(memory.readByte(addr))
                        << "\" doesn't match expected value \""
                        << "0x" << std::setw(2) << static_cast<int>(byte)
                        << "\"!" <<  std::endl;
                        return 1;
                    }
                }

                cpu.reset();
            }
        }
    } else {
        for (int opcode = 0; opcode < 256; opcode++) {
            const CPU::Instruction inst = CPU::table[opcode];

            if (inst.operation == nullptr) continue;

            std::stringstream stream;
            stream << std::hex << std::setw(2) << std::setfill('0') << opcode;
            std::string testFile( stream.str().append(".json") );
            std::string testPath = "C:\\Users\\Chase\\Downloads\\65x02-main\\65x02-main\\nes6502\\v1\\";

            std::ifstream jFile(testPath.append(testFile));
            json tests = json::parse(jFile);

            for (const json& test : tests) {
                auto name = test.at("name");

                // Set CPU state
                json testState = test.at("initial");
                CPU::CPUState cpuState = {
                    .PCState = testState.at("pc"),
                    .AState = testState.at("a"),
                    .XState = testState.at("x"),
                    .YState = testState.at("y"),
                    .SRState = testState.at("p"),
                    .SPState = testState.at("s"),
                };
                cpu.setCPUState(cpuState);

                // Load test program
                json initRam = test.at("initial").at("ram");
                for (const json& element : initRam) {
                    uint16_t addr = element.at(0);
                    uint16_t byte = element.at(1);
                    memory.writeByte(addr, byte);
                }

                cpu.step();

                json final = test.at("final");

                // Big ugly result checker
                if (cpu.getProgramCounter() != static_cast<int>(final.at("pc"))) {
                    std::cout << "Program Counter \""
                    << std::hex << std::setfill('0')
                    << "0x" << std::setw(2) << static_cast<int>(cpu.getProgramCounter())
                    << "\" doesn't match expected value \""
                    << "0x" << std::setw(2) << static_cast<int>(final.at("pc"))
                    << "\"!" <<  std::endl;
                    return 1;
                }
                if (cpu.getAccumulator() != static_cast<int>(final.at("a"))) {
                    std::cout << "Accumulator \""
                    << std::hex << std::setfill('0')
                    << "0x" << std::setw(2) << static_cast<int>(cpu.getAccumulator())
                    << "\" doesn't match expected value \""
                    << "0x" << std::setw(2) << static_cast<int>(final.at("a"))
                    << "\"!" <<  std::endl;
                    return 1;
                }
                if (cpu.getXRegister() != static_cast<int>(final.at("x"))) {
                    std::cout << "X Register \""
                    << std::hex << std::setfill('0')
                    << "0x" << std::setw(2) << static_cast<int>(cpu.getXRegister())
                    << "\" doesn't match expected value \""
                    << "0x" << std::setw(2) << static_cast<int>(final.at("x"))
                    << "\"!" <<  std::endl;
                    return 1;
                }
                if (cpu.getYRegister() != static_cast<int>(final.at("y"))) {
                    std::cout << "Y Register \""
                    << std::hex << std::setfill('0')
                    << "0x" << std::setw(2) << static_cast<int>(cpu.getYRegister())
                    << "\" doesn't match expected value \""
                    << "0x" << std::setw(2) << static_cast<int>(final.at("y"))
                    << "\"!" <<  std::endl;
                    return 1;
                }
                if (cpu.getStatusRegister() != static_cast<int>(final.at("p"))) {
                    std::cout << "Status Register \""
                    << std::hex << std::setfill('0')
                    << "0x" << std::setw(2) << static_cast<int>(cpu.getStatusRegister())
                    << "\" doesn't match expected value \""
                    << "0x" << std::setw(2) << static_cast<int>(final.at("p"))
                    << "\"!" <<  std::endl;
                    return 1;
                }
                if (cpu.getStackPointer() != static_cast<int>(final.at("s"))) {
                    std::cout << "Stack Pointer \""
                    << std::hex << std::setfill('0')
                    << "0x" << std::setw(2) << static_cast<int>(cpu.getStackPointer())
                    << "\" doesn't match expected value \""
                    << "0x" << std::setw(2) << static_cast<int>(final.at("s"))
                    << "\"!" <<  std::endl;
                    return 1;
                }
                if (cpu.cycleCount != test.at("cycles").size()) {
                    std::cout << "Cycle Count \""
                    << static_cast<int>(cpu.cycleCount)
                    << "\" doesn't match expected value \""
                    << static_cast<int>(final.at("s"))
                    << "\"!" <<  std::endl;
                    return 1;
                }

                json finalRam = final.at("ram");
                for (const json& element : finalRam) {
                    uint16_t addr = element.at(0);
                    uint8_t byte = element.at(1);

                    if (memory.readByte(addr) != byte) {
                        std::cout << "Memory Register \""
                        << static_cast<int>(addr) << " = "
                        << std::hex << std::setfill('0')
                        << "0x" << std::setw(2) << static_cast<int>(memory.readByte(addr))
                        << "\" doesn't match expected value \""
                        << "0x" << std::setw(2) << static_cast<int>(byte)
                        << "\"!" <<  std::endl;
                        return 1;
                    }
                }

                cpu.reset();
            }

            std::cout << "All tests for opcode 0x" << std::hex << std::setfill('0') << std::setw(2) << opcode << " completed successfully!" << std::endl;
        }
    }
    std::cout << "All tests complete!" << std::endl;

    return 0;
}