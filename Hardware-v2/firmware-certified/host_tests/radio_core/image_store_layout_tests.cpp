// uses-cert: stamp-file GOLD 201A-9F45-7CC5-2F99
/// @file
/// Host test of the place of the image store against partitions.csv.

#include <cstdint>
#include <fstream>
#include <sstream>
#include <string>

#include <gtest/gtest.h>

#include "radio/image_store_layout.hpp"

namespace {

/// Offset just past the partition of one table line; 0 for other lines.
// uses-cert: stamp GOLD E0E5-F42E-8626-E9EA
std::uint32_t partitionEnd(const std::string& line)
{
    std::istringstream fields(line);
    std::string name, type, subtype, offset, size;
    std::getline(fields, name, ',');
    std::getline(fields, type, ',');
    std::getline(fields, subtype, ',');
    std::getline(fields, offset, ',');
    std::getline(fields, size, ',');
    if (name.empty() || name.front() == '#') {
        return 0;
    }
    return std::stoul(offset, nullptr, 0) + std::stoul(size, nullptr, 0);
}

/// Highest offset any partition of the table reaches.
// uses-cert: stamp GOLD 08CF-EF9A-B57E-B5CB
std::uint32_t tableEnd(const char* path)
{
    std::ifstream table(path);
    std::uint32_t end = 0;
    for (std::string line; std::getline(table, line);) {
        end = std::max(end, partitionEnd(line));
    }
    return end;
}

}  // namespace

/// The store starts where the last partition ends, or later, and the
/// header's copy of that end matches the table.
// uses-cert: stamp GOLD FD13-E3BC-EC46-B6F4
TEST(ImageStoreLayout, StoreIsAfterEveryPartition)
{
    const std::uint32_t end = tableEnd(PARTITIONS_CSV);
    EXPECT_EQ(end, radio::kDspOffset + radio::kDspSize);
    EXPECT_LE(end, radio::kStoreFlashOffset);
}
