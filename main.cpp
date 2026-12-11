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

    if (argc == 2) {
        std::string arg = argv[1];

        std::stringstream stream;
        stream << std::hex << arg;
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
            if (cpu.getProgramCounter() != final.at("pc")) {
                std::cout << "Program Counter \"" << cpu.getProgramCounter() << "\" doesn't match expected value \"" << final.at("pc") << "\"!" <<  std::endl;
                return 1;
            }
            if (cpu.getAccumulator() != final.at("a")) {
                std::cout << "Accumulator \"" << cpu.getAccumulator() << "\" doesn't match expected value \"" << final.at("a") << "\"!" <<  std::endl;
                return 1;
            }
            if (cpu.getXRegister() != final.at("x")) {
                std::cout << "X Register \"" << cpu.getXRegister() << "\" doesn't match expected value \"" << final.at("x") << "\"!" <<  std::endl;
                return 1;
            }
            if (cpu.getYRegister() != final.at("y")) {
                std::cout << "Y Register \"" << cpu.getYRegister() << "\" doesn't match expected value \"" << final.at("y") << "\"!" <<  std::endl;
                return 1;
            }
            if (cpu.getStatusRegister() != final.at("p")) {
                std::cout << "Status Register \"" << cpu.getStatusRegister() << "\" doesn't match expected value \"" << final.at("p") << "\"!" <<  std::endl;
                return 1;
            }
            if (cpu.getStackPointer() != final.at("s")) {
                std::cout << "Stack Pointer \"" << cpu.getStackPointer() << "\" doesn't match expected value \"" << final.at("s") << "\"!" <<  std::endl;
                return 1;
            }
            if (cpu.cycleCount != test.at("cycles").size()) {
                std::cout << "Cycle Count \"" << cpu.cycleCount << "\" doesn't match expected value \"" << test.at("cycles").size() << "\"!" <<  std::endl;
                return 1;
            }

            json finalRam = final.at("ram");
            for (const json& element : finalRam) {
                uint16_t addr = element.at(0);
                uint8_t byte = element.at(1);

                if (memory.readByte(addr) != byte) {
                    std::cout << "RAM @ register " << addr << " = " << memory.readByte(addr) << " doesn't match expected value \"" << byte << "\"!" <<  std::endl;
                    return 1;
                }
            }

            cpu.reset();
        }

        return 0;
    }

    for (int opcode = 0; opcode < 256; opcode++) {
        const CPU::Instruction inst = CPU::table[opcode];

        if (inst.operation == nullptr) continue;

        std::stringstream stream;
        stream << std::hex << opcode;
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
            if (cpu.getProgramCounter() != final.at("pc")) {
                std::cout << "Program Counter \"" << cpu.getProgramCounter() << "\" doesn't match expected value \"" << final.at("pc") << "\"!" <<  std::endl;
                return 1;
            }
            if (cpu.getAccumulator() != final.at("a")) {
                std::cout << "Accumulator \"" << cpu.getAccumulator() << "\" doesn't match expected value \"" << final.at("a") << "\"!" <<  std::endl;
                return 1;
            }
            if (cpu.getXRegister() != final.at("x")) {
                std::cout << "X Register \"" << cpu.getXRegister() << "\" doesn't match expected value \"" << final.at("x") << "\"!" <<  std::endl;
                return 1;
            }
            if (cpu.getYRegister() != final.at("y")) {
                std::cout << "Y Register \"" << cpu.getYRegister() << "\" doesn't match expected value \"" << final.at("y") << "\"!" <<  std::endl;
                return 1;
            }
            if (cpu.getStatusRegister() != final.at("p")) {
                std::cout << "Status Register \"" << cpu.getStatusRegister() << "\" doesn't match expected value \"" << final.at("p") << "\"!" <<  std::endl;
                return 1;
            }
            if (cpu.getStackPointer() != final.at("s")) {
                std::cout << "Stack Pointer \"" << cpu.getStackPointer() << "\" doesn't match expected value \"" << final.at("s") << "\"!" <<  std::endl;
                return 1;
            }
            if (cpu.cycleCount != test.at("cycles").size()) {
                std::cout << "Cycle Count \"" << cpu.cycleCount << "\" doesn't match expected value \"" << test.at("cycles").size() << "\"!" <<  std::endl;
                return 1;
            }

            json finalRam = final.at("ram");
            for (const json& element : finalRam) {
                uint16_t addr = element.at(0);
                uint8_t byte = element.at(1);

                if (memory.readByte(addr) != byte) {
                    std::cout << "RAM @ register " << addr << " = " << memory.readByte(addr) << " doesn't match expected value \"" << byte << "\"!" <<  std::endl;
                    return 1;
                }
            }

            cpu.reset();
        }
    }

    std::cout << "All tests complete!" << std::endl;

    return 0;
}