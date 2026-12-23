#pragma once
#include <cstdint>
#include <string>

enum class RomStatus {
    NoRom = 0,
    VerifiedUSA = 1,
    VerifiedEU = 2,
    VerifiedJP = 3,
    UnknownRom = 4,
    ReadError = 5
};

struct GbaRomInfo {
    bool loaded = false;
    RomStatus status = RomStatus::NoRom;
    std::string path;
    std::string title;
    std::string gameCode;
    std::string makerCode;
    std::string sha1Hex;
    uint8_t version = 0;
    uint64_t sizeBytes = 0;

    static constexpr const char* kSha1USA = "b4bd50e4131b027c334547b4524e2dbbd4227130";
    static constexpr const char* kSha1EU  = "cff199b36ff173fb6faf152653d1bccf87c26fb7";

    static GbaRomInfo inspectFile(const std::string& path);
    static std::string computeSha1(const uint8_t* data, size_t len);
    std::string statusLabel() const;
    bool canLaunchNative() const;
};
