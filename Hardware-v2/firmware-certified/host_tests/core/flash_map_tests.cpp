// uses-cert: stamp-file GOLD F985-0899-A14F-471B
/// @file
/// Tests that the flash map and partitions.csv say the same.
#include <gtest/gtest.h>

#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "core/flash_map.hpp"
#include "flash_map_test_constants.hpp"

namespace {

using core::FlashRegion;
using Table = std::map<std::string, FlashRegion>;

/// The comma separated fields of a line, without blanks.
// uses-cert: stamp GOLD 938D-627D-B7C2-27FB
std::vector<std::string> fieldsOf(const std::string &line)
{
    std::istringstream input(line);
    std::vector<std::string> fields;
    for (std::string field; std::getline(input, field, ',');) {
        std::erase(field, ' ');
        fields.push_back(field);
    }
    return fields;
}

/// The bytes written in a field, in any base.
// uses-cert: stamp GOLD E379-BB3E-1582-0E6A
core::Size<core::bytes> bytesOf(const std::string &field)
{
    return core::Size<core::bytes>{std::stoll(field, nullptr, 0)};
}

/// The region a row describes.
// uses-cert: stamp GOLD 90C8-399C-904D-51FA
FlashRegion regionOf(const std::vector<std::string> &row)
{
    const core::FlashOffset start{bytesOf(row.at(core_test::kOffsetColumn))};
    return FlashRegion::make(start, bytesOf(row.at(core_test::kSizeColumn)))
        .value();
}

/// The data rows of partitions.csv by name.
// uses-cert: stamp GOLD B833-C1B2-AA21-F0E4
Table readPartitions()
{
    std::ifstream file(PARTITIONS_CSV);
    Table table;
    for (std::string line; std::getline(file, line);) {
        if (line.empty() || line.starts_with('#')) {
            continue;
        }
        const auto row = fieldsOf(line);
        table.emplace(row.at(core_test::kNameColumn), regionOf(row));
    }
    return table;
}

/// The regions of the map that are rows of the partition table.
// uses-cert: stamp GOLD D3D8-2343-47B3-640A
Table mappedPartitions()
{
    return {{"nvs", core::kNvsRegion},
            {"otadata", core::kOtaDataRegion},
            {"nvs_keys", core::kNvsKeysRegion},
            {"phy_init", core::kPhyInitRegion},
            {"ota_0", core::kOta0Region},
            {"ota_1", core::kOta1Region},
            {"dsp", core::kDspRegion}};
}

// uses-cert: stamp GOLD CE52-92BE-51A7-2BF4
TEST(FlashMap, EveryTableRowIsTheRegionOfTheSameName)
{
    const Table mapped = mappedPartitions();
    for (const auto &[name, region] : readPartitions()) {
        ASSERT_TRUE(mapped.contains(name)) << name;
        EXPECT_TRUE(mapped.at(name) == region) << name;
    }
}

// uses-cert: stamp GOLD 55FE-9959-D6A4-8A53
TEST(FlashMap, EveryMappedPartitionIsInTheTable)
{
    EXPECT_EQ(readPartitions().size(), mappedPartitions().size());
}

// uses-cert: stamp GOLD 7D0F-517E-5EC9-AA77
TEST(FlashMap, TheImageStoreTouchesNoNeighbour)
{
    EXPECT_FALSE(core::kImageStoreRegion.overlaps(core::kDspRegion));
    EXPECT_FALSE(core::kImageStoreRegion.overlaps(core::kOta1Region));
}

}  // namespace
