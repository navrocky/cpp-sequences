#pragma once

#include <QString>
#include <cstdint>

constexpr std::uint32_t calcCrc32(const char* str)
{
    std::uint32_t crc_table[256] = {};
    for (int i = 0; i < 256; i++) {
        std::uint32_t crc = i;
        for (int j = 0; j < 8; j++)
            crc = crc & 1 ? (crc >> 1) ^ 0xEDB88320UL : crc >> 1;
        crc_table[i] = crc;
    };

    std::uint32_t crc = 0xFFFFFFFFUL;
    while (true) {
        auto ch = *str++;
        if (ch == 0)
            break;
        crc = crc_table[(crc ^ ch) & 0xFF] ^ (crc >> 8);
    }

    return crc ^ 0xFFFFFFFFUL;
}

#define MIGRATION_DESCR(key, name) \
    Descriptor descriptor() override { return { key, name, migrationCrc32 }; }

#define MIGRATION_IMPL(...)                                              \
    static const std::uint32_t migrationCrc32 = calcCrc32(#__VA_ARGS__); \
    __VA_ARGS__

namespace DB {

class DataMigration {
public:
    struct Descriptor {
        QString key;
        QString name;
        std::uint32_t crc32;
    };

    virtual ~DataMigration();
    virtual Descriptor descriptor() = 0;
};

}
