#include "gba_rom_info.hpp"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <vector>

namespace {
struct Sha1Ctx {
    uint32_t state[5];
    uint64_t count;
    uint8_t buffer[64];
};

static inline uint32_t rotl32(uint32_t v, int bits) {
    return (v << bits) | (v >> (32 - bits));
}

static void sha1Transform(uint32_t state[5], const uint8_t block[64]) {
    uint32_t w[80];
    for (int i = 0; i < 16; ++i) {
        w[i] = (uint32_t(block[i * 4 + 0]) << 24) |
               (uint32_t(block[i * 4 + 1]) << 16) |
               (uint32_t(block[i * 4 + 2]) << 8)  |
               (uint32_t(block[i * 4 + 3]));
    }
    for (int i = 16; i < 80; ++i) {
        w[i] = rotl32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    }

    uint32_t a = state[0];
    uint32_t b = state[1];
    uint32_t c = state[2];
    uint32_t d = state[3];
    uint32_t e = state[4];

    for (int i = 0; i < 80; ++i) {
        uint32_t f, k;
        if (i < 20) {
            f = (b & c) | ((~b) & d);
            k = 0x5A827999u;
        } else if (i < 40) {
            f = b ^ c ^ d;
            k = 0x6ED9EBA1u;
        } else if (i < 60) {
            f = (b & c) | (b & d) | (c & d);
            k = 0x8F1BBCDCu;
        } else {
            f = b ^ c ^ d;
            k = 0xCA62C1D6u;
        }
        uint32_t temp = rotl32(a, 5) + f + e + k + w[i];
        e = d;
        d = c;
        c = rotl32(b, 30);
        b = a;
        a = temp;
    }

    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
}

static void sha1Init(Sha1Ctx& ctx) {
    ctx.state[0] = 0x67452301u;
    ctx.state[1] = 0xEFCDAB89u;
    ctx.state[2] = 0x98BADCFEu;
    ctx.state[3] = 0x10325476u;
    ctx.state[4] = 0xC3D2E1F0u;
    ctx.count = 0;
    std::memset(ctx.buffer, 0, sizeof(ctx.buffer));
}

static void sha1Update(Sha1Ctx& ctx, const uint8_t* data, size_t len) {
    size_t idx = static_cast<size_t>((ctx.count >> 3) & 63);
    ctx.count += static_cast<uint64_t>(len) << 3;
    size_t part = 64 - idx;
    size_t i = 0;
    if (len >= part) {
        std::memcpy(&ctx.buffer[idx], data, part);
        sha1Transform(ctx.state, ctx.buffer);
        for (i = part; i + 63 < len; i += 64) {
            sha1Transform(ctx.state, &data[i]);
        }
        idx = 0;
    }
    if (i < len) {
        std::memcpy(&ctx.buffer[idx], &data[i], len - i);
    }
}

static void sha1Final(Sha1Ctx& ctx, uint8_t digest[20]) {
    uint8_t bits[8];
    for (int i = 0; i < 8; ++i) {
        bits[i] = static_cast<uint8_t>((ctx.count >> ((7 - i) * 8)) & 0xFF);
    }
    size_t idx = static_cast<size_t>((ctx.count >> 3) & 63);
    size_t padLen = (idx < 56) ? (56 - idx) : (120 - idx);
    uint8_t pad[128] = {0};
    pad[0] = 0x80;
    sha1Update(ctx, pad, padLen);
    sha1Update(ctx, bits, 8);
    for (int i = 0; i < 20; ++i) {
        digest[i] = static_cast<uint8_t>((ctx.state[i >> 2] >> ((3 - (i & 3)) * 8)) & 0xFF);
    }
}

static std::string cleanAscii(const uint8_t* p, size_t n) {
    std::string out;
    out.reserve(n);
    for (size_t i = 0; i < n; ++i) {
        if (p[i] == 0) break;
        if (p[i] >= 32 && p[i] <= 126) out.push_back(static_cast<char>(p[i]));
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}
} // namespace

std::string GbaRomInfo::computeSha1(const uint8_t* data, size_t len) {
    Sha1Ctx ctx;
    sha1Init(ctx);
    sha1Update(ctx, data, len);
    uint8_t digest[20];
    sha1Final(ctx, digest);
    char hex[41];
    for (int i = 0; i < 20; ++i) {
        std::snprintf(&hex[i * 2], 3, "%02x", digest[i]);
    }
    hex[40] = '\0';
    return std::string(hex);
}

GbaRomInfo GbaRomInfo::inspectFile(const std::string& path) {
    GbaRomInfo info;
    info.path = path;
    if (path.empty()) {
        info.status = RomStatus::NoRom;
        return info;
    }

    std::ifstream ifs(path, std::ios::binary | std::ios::ate);
    if (!ifs) {
        info.status = RomStatus::ReadError;
        return info;
    }
    std::streamsize sz = ifs.tellg();
    if (sz < 0xC0) {
        info.status = RomStatus::ReadError;
        return info;
    }
    info.sizeBytes = static_cast<uint64_t>(sz);
    ifs.seekg(0, std::ios::beg);

    uint8_t hdr[0xC0];
    if (!ifs.read(reinterpret_cast<char*>(hdr), 0xC0)) {
        info.status = RomStatus::ReadError;
        return info;
    }

    info.title     = cleanAscii(&hdr[0xA0], 12);
    info.gameCode  = cleanAscii(&hdr[0xAC], 4);
    info.makerCode = cleanAscii(&hdr[0xB0], 2);
    info.version   = hdr[0xBC];
    info.loaded    = true;

    // Stream SHA-1 in 256 KB chunks so 4 GB phones use almost zero extra RAM
    ifs.seekg(0, std::ios::beg);
    Sha1Ctx ctx;
    sha1Init(ctx);
    std::vector<uint8_t> buf(262144);
    while (ifs) {
        ifs.read(reinterpret_cast<char*>(buf.data()), static_cast<std::streamsize>(buf.size()));
        std::streamsize got = ifs.gcount();
        if (got > 0) sha1Update(ctx, buf.data(), static_cast<size_t>(got));
    }
    uint8_t digest[20];
    sha1Final(ctx, digest);
    char hex[41];
    for (int i = 0; i < 20; ++i) {
        std::snprintf(&hex[i * 2], 3, "%02x", digest[i]);
    }
    hex[40] = '\0';
    info.sha1Hex = std::string(hex);

    if (info.sha1Hex == kSha1USA) {
        info.status = RomStatus::VerifiedUSA;
    } else if (info.sha1Hex == kSha1EU) {
        info.status = RomStatus::VerifiedEU;
    } else if (info.gameCode == "BZMJ") {
        info.status = RomStatus::VerifiedJP;
    } else {
        info.status = RomStatus::UnknownRom;
    }
    return info;
}

std::string GbaRomInfo::statusLabel() const {
    switch (status) {
        case RomStatus::NoRom:       return "NO ROM LOADED";
        case RomStatus::VerifiedUSA: return "VERIFIED USA (BZME)";
        case RomStatus::VerifiedEU:  return "VERIFIED EU (BZMP)";
        case RomStatus::VerifiedJP:  return "DETECTED JP (BZMJ)";
        case RomStatus::UnknownRom:  return "ROM MISMATCH (NEED MINISH CAP)";
        case RomStatus::ReadError:   return "READ ERROR";
    }
    return "UNKNOWN";
}

bool GbaRomInfo::canLaunchNative() const {
    return loaded && (status == RomStatus::VerifiedUSA ||
                      status == RomStatus::VerifiedEU ||
                      status == RomStatus::VerifiedJP);
}
