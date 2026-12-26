// uses-cert: stamp-file GOLD A412-3142-4032-B188
/// @file
/// The commands looked at in the sources: nothing composed handles a write
/// of a memory that the idle switch-off leaves without supply.

#include <algorithm>
#include <array>
#include <filesystem>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "storage_core/source_text.hpp"

namespace {

/// The commands that would write the self boot EEPROM or the radio memory.
constexpr auto kMemoryWrites = std::to_array<std::string_view>(
    {"WriteEeprom", "DspEepromWrite"});

/// The only source that may name them: the table of the rules.
constexpr char kRuleTable[] = "command_rules.hpp";

/// Expects the file to name none of them, unless it is the rule table.
// uses-cert: stamp GOLD E9D8-4A07-E109-46BC
void expectNoMemoryWrite(const std::filesystem::path& path)
{
    if (path.filename() == kRuleTable) {
        return;
    }
    const std::string text = storage_test::textOf(path);
    for (const std::string_view name : kMemoryWrites) {
        EXPECT_EQ(text.find(name), std::string::npos) << path << " " << name;
    }
}

/// Looks at every file below the folder; how many there were.
// uses-cert: stamp GOLD BEC7-0C5F-D932-8C5F
int lookBelow(const std::filesystem::path& root)
{
    int seen = 0;
    for (const auto& entry :
         std::filesystem::recursive_directory_iterator(root)) {
        if (entry.is_regular_file()) {
            expectNoMemoryWrite(entry.path());
            ++seen;
        }
    }
    return seen;
}

// Who composes one must first hold the idle switch-off during the write.
// uses-cert: stamp GOLD 63D7-EB1C-E5EB-FA7F
TEST(CommandInventory, NoHandlerWritesTheAnalogMemories)
{
    EXPECT_GT(lookBelow(DIGIRADIO_COMPONENTS_DIR), 0);
    EXPECT_GT(lookBelow(DIGIRADIO_MAIN_DIR), 0);
}

}  // namespace
