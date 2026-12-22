// uses-cert: stamp-file GOLD 81F7-A941-D9F1-56EC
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
// uses-cert: stamp GOLD 03D8-3F95-6A98-D016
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
// uses-cert: stamp GOLD 0670-7B0F-8AC9-0D1A
core::Size<core::bytes> bytesOf(const std::string &field)
{
    return core::Size<core::bytes>{std::stoll(field, nullptr, 0)};
}

/// The region a row describes.
// uses-cert: stamp GOLD 6DE9-5F55-91DE-A9C0
FlashRegion regionOf(const std::vector<std::string> &row)
{
    const core::FlashOffset start{bytesOf(row.at(core_test::kOffsetColumn))};
    return FlashRegion::make(start, bytesOf(row.at(core_test::kSizeColumn)))
        .value();
}

/// The data rows of partitions.csv by name.
// uses-cert: stamp GOLD D666-4663-715C-06F1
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
// uses-cert: stamp GOLD C92C-080C-63F2-B94C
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

// uses-cert: stamp GOLD 701A-1A89-781E-F744
TEST(FlashMap, EveryTableRowIsTheRegionOfTheSameName)
{
    const Table mapped = mappedPartitions();
    for (const auto &[name, region] : readPartitions()) {
        ASSERT_TRUE(mapped.contains(name)) << name;
        EXPECT_TRUE(mapped.at(name) == region) << name;
    }
}

// uses-cert: stamp GOLD 322A-5736-F91E-87BC
TEST(FlashMap, EveryMappedPartitionIsInTheTable)
{
    EXPECT_EQ(readPartitions().size(), mappedPartitions().size());
}

// uses-cert: stamp GOLD 63AD-88E9-C427-8DDF
TEST(FlashMap, TheImageStoreTouchesNoNeighbour)
{
    EXPECT_FALSE(core::kImageStoreRegion.overlaps(core::kDspRegion));
    EXPECT_FALSE(core::kImageStoreRegion.overlaps(core::kOta1Region));
}

}  // namespace
