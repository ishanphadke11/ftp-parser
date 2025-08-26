#include "FTPParser.hpp"
#include <iostream>
#include <fstream>
#include <cstring>
#include <algorithm>
#include <map>
#include <sstream>

namespace NetworkParser {

Parser* parser = nullptr;

Stats FTPParser::parsePacket(const uint8_t* packet, size_t length, size_t offset, Stats ip_add_stats) {
    if (length <= offset) {
        std::cerr << "Error: Malformed FTP packet - insufficient data." << std::endl;
        return ip_add_stats;
    }

    const char* ftpData = reinterpret_cast<const char*>(packet + offset);
    size_t ftpDataLength = length - offset;

    std::string ftpMessage(ftpData, ftpDataLength);
    ftpMessage = sanitizeString(ftpMessage);

    ftpTotalPackets++;
    ftpTotalBytes += (length - offset);

    // Split FTP message into lines
    std::vector<std::string> lines;
    std::istringstream stream(ftpMessage);
    std::string line;
    while (std::getline(stream, line)) {
        lines.push_back(line);
    }

    // Process each line
    for (const auto& line : lines) {
        FTPHeader ftpHeader;

        // Parse command/response
        if (!line.empty() && isdigit(line[0])) {
            ftpHeader.responseCode = extractResponseCode(line);
            ftpResponses[ftpHeader.responseCode]++;
        } else {
            ftpHeader.command = extractCommand(line);
            ftpHeader.filename = extractFilename(line, ftpHeader.command);

            if (!ftpHeader.command.empty()) {
                ftpCommands[ftpHeader.command]++;

                if (!ftpHeader.filename.empty()) {
                    ftpFilenames[ftpHeader.filename]++;
                }
            }
        }
    }

    return ip_add_stats;
}

std::string FTPParser::sanitizeString(const std::string& input) {
    std::string output;
    for (char c : input) {
        if (c >= 0x20 && c <= 0x7E) { // Printable ASCII only
            output += c;
        }
    }
    // Remove any remaining control characters
    output.erase(std::remove_if(output.begin(), output.end(), 
        [](char c) { return c == '\r' || c == '\n'; }), output.end());
    return output;
}

std::string FTPParser::extractCommand(const std::string& message) {
    size_t spacePos = message.find(' ');
    if (spacePos == std::string::npos) return message;

    std::string command = message.substr(0, spacePos);
    std::transform(command.begin(), command.end(), command.begin(), ::toupper);
    return command;
}

std::string FTPParser::extractResponseCode(const std::string& message) {
    if (message.length() >= 3 && isdigit(message[0])) {
        return message.substr(0, 3);  // Return first 3 digits as response code
    }
    return "000";  // Default for malformed response
}

std::string FTPParser::extractFilename(const std::string& message, const std::string& command) {
    if (command == "RETR" || command == "STOR" || command == "DELE" || command == "LIST") {
        size_t spacePos = message.find(' ');
        if (spacePos != std::string::npos) {
            std::string filename = message.substr(spacePos + 1);
            size_t crlfPos = filename.find('\r');
            if (crlfPos != std::string::npos) {
                filename = filename.substr(0, crlfPos);
            }
            return sanitizeString(filename);
        }
    }
    return "";
}

size_t FTPParser::getOffset() const {
    return 0;  // No offset for now
}

std::string FTPParser::nextParser() const {
    return "None";  // No further parser
}

void FTPParser::generateReport() {
    // Ensure the output directory exists
    std::ofstream generalFile("output-ftp-csv-files/ftp-general-summary.csv");
    if (generalFile.is_open()) {
        generalFile << "#packets,bytes\n";
        generalFile << ftpTotalPackets << "," << ftpTotalBytes << "\n";
        generalFile.close();
    } else {
        std::cerr << "Error opening general summary file." << std::endl;
    }

    // Command statistics
    std::ofstream commandFile("output-ftp-csv-files/ftp-commands.csv");
    if (commandFile.is_open()) {
        commandFile << "command,#count\n";
        for (const auto& [cmd, count] : ftpCommands) {
            commandFile << cmd << "," << count << "\n";
        }
        commandFile.close();
    } else {
        std::cerr << "Error opening command file." << std::endl;
    }

    // Response statistics
    std::ofstream responseFile("output-ftp-csv-files/ftp-responses.csv");
    if (responseFile.is_open()) {
        responseFile << "response_code,#count\n";
        for (const auto& [code, count] : ftpResponses) {
            responseFile << code << "," << count << "\n";
        }
        responseFile.close();
    } else {
        std::cerr << "Error opening response file." << std::endl;
    }

    // Filename statistics
    std::ofstream filenameFile("output-ftp-csv-files/ftp-filenames.csv");
    if (filenameFile.is_open()) {
        filenameFile << "filename,#count\n";
        for (const auto& [file, count] : ftpFilenames) {
            filenameFile << file << "," << count << "\n";
        }
        filenameFile.close();
    } else {
        std::cerr << "Error opening filename file." << std::endl;
    }
}

extern "C" {
    Parser* createNewParser() {
        return new FTPParser();
    }

    void destroyParser(Parser* p) {
        delete p;
    }

    void genReport() {
        FTPParser::generateReport();
    }
}

} // namespace NetworkParser