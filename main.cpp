//
// Created by Chase on 12/9/2026.
//
#include "cpu.h"
#include <fstream>
#include <iostream>
#include <iomanip>
#include <nlohmann/json.hpp>
using nlohmann::json;

#define TESTS_PATH "C:\\Users\\Chase\\Downloads\\65x02-main\\65x02-main\\nes6502\\v1\\"
#define NESTEST_PATH "C:\\Users\\Chase\\Downloads\\"

int main(int argc, char**argv) {
    MemoryBus memory;
    CPU cpu(&memory);

    // Debug
    // std::cerr << "argc = " << argc << '\n';
    // for (int i = 0; i < argc; ++i)
    //     std::cerr << "argv[" << i << "] = " << argv[i] << '\n';

    if (argc > 1) {
        if (std::string(argv[1]) == "MAX") {
            for (const std::filesystem::directory_entry testFile : std::filesystem::directory_iterator(TESTS_PATH)) {
                if (testFile.is_regular_file()) {
                    std::string fileName = testFile.path().filename().string();
                    std::string opcodeStr = fileName.substr(0, fileName.find_last_of('.'));
                    uint8_t opcode = static_cast<uint8_t>(std::stoi(opcodeStr, nullptr, 16));
                    std::cout << opcodeStr << std::endl;

                    if (cpu.table[opcode].operation == nullptr) {
                        std::cout << "Opcode " << opcodeStr << " was not implemented. Skipping tests." << std::endl;
                        continue;
                    };

                    std::ifstream jFile(testFile.path());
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

                    std::cout << "All tests for opcode 0x" << std::hex << std::setfill('0') << std::setw(2) << opcodeStr << " completed successfully!" << std::endl;
                }
            }

            return 0;
        }

        if (std::string(argv[1]) == "NES") {
            cpu.setCPUState({
                .PCState = 0xC000,
                .AState = 0, .XState = 0, .YState = 0,
                .SRState = 0x24,
                .SPState = 0xFD,
            });

            std::ifstream file(NESTEST_PATH "nestest.nes", std::ios::binary);

            if (!file) {
                std::cerr << "Couldn't open " << NESTEST_PATH "nestest.nes" << '\n';
                return 1;
            }

            std::vector<uint8_t> data((std::istreambuf_iterator<char>(file)), {});

            size_t prgSize = data[4] * 0x4000;
            const uint8_t* prg = data.data() + 16;

            for (size_t i = 0; i < prgSize; ++i)
                memory.writeByte(0x8000 + i, prg[i]);

            if (prgSize == 0x4000)
                for (size_t i = 0; i < 0x4000; ++i)
                    memory.writeByte(0xC000 + i, prg[i]);

            cpu.run();

            return 0;
        }

        for (int opcodeIndex = 0; opcodeIndex < argc - 1; opcodeIndex++) {
            std::stringstream stream;
            stream << std::hex << std::setw(2) << std::setfill('0') << argv[opcodeIndex + 1];
            std::string testFile( stream.str().append(".json") );
            std::string testPath = TESTS_PATH;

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

            std::cout << "All tests for opcode 0x" << std::hex << std::setfill('0') << std::setw(2) << stream.str() << " completed successfully!" << std::endl;
        }
    } else {
        for (int opcode = 0; opcode < 256; opcode++) {
            const CPU::Instruction inst = CPU::table[opcode];

            if (inst.operation == nullptr) continue;

            std::stringstream stream;
            stream << std::hex << std::setw(2) << std::setfill('0') << opcode;
            std::string testFile( stream.str().append(".json") );
            std::string testPath = TESTS_PATH;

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