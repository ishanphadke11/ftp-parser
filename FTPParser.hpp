#pragma once
#include "Parser.hpp"
#include <iostream>
#include <string>
#include <unordered_map>

namespace NetworkParser {

static size_t ftpTotalPackets = 0;
static size_t ftpTotalBytes = 0;
static std::unordered_map<std::string, size_t> ftpCommands;
static std::unordered_map<std::string, size_t> ftpResponses;
static std::unordered_map<std::string, size_t> ftpFilenames;

class FTPParser : public Parser {
public:
    Stats parsePacket(const uint8_t* packet, size_t length, size_t offset, Stats ip_add_stats) override;
    std::string nextParser() const override;
    static void generateReport() __attribute__((visibility("default")));
    size_t getOffset() const override;

private:
    static std::string sanitizeString(const std::string& input);
    static std::string extractCommand(const std::string& message);
    static std::string extractResponseCode(const std::string& message);
    static std::string extractFilename(const std::string& message, const std::string& command);
};

extern "C" {
    Parser* createNewParser();
    void destroyParser(Parser* p);
    void genReport();
}

#pragma pack(push, 1)
struct FTPHeader {
    std::string command;
    std::string responseCode;
    std::string filename;
    std::string arguments;
};
#pragma pack(pop)

} // namespace NetworkParser