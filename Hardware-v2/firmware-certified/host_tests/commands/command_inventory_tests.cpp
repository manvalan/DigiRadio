// uses-cert: stamp-file GOLD 6075-0A64-F77B-3DD5
/// @file
/// The commands looked at in the sources: nothing composed handles a write
/// of a memory that the idle switch-off leaves without supply.

#include <algorithm>
#include <array>
#include <filesystem>
#include <iterator>
#include <string>
#include <string_view>

#include <gtest/gtest.h>

#include "commands/command_rules.hpp"
#include "storage_core/source_text.hpp"

namespace {

/// A command of the table and its name in the sources.
// uses-cert: stamp GOLD 5FE0-938F-E4BE-357D
struct NamedCommand {
    commands::CommandId id;
    std::string_view name;
};

/// The commands that would write the self boot EEPROM or the radio memory.
constexpr auto kMemoryWrites = std::to_array<NamedCommand>({
    {commands::CommandId::WriteEeprom, "WriteEeprom"},
    {commands::CommandId::DspEepromWrite, "DspEepromWrite"},
});

/// Whether the table calls the command a write of a memory chip.
// uses-cert: stamp GOLD AD30-739E-4E15-861F
constexpr bool writesMemory(commands::CommandId id)
{
    return commands::findRule(id)->sideEffect ==
           commands::SideEffect::MemoryWrite;
}

// The one other write is WriteExternalFlash: U3 keeps its supply at a cut.
static_assert(writesMemory(commands::CommandId::WriteExternalFlash) &&
              std::ranges::all_of(kMemoryWrites, writesMemory,
                                  &NamedCommand::id));
static_assert(
    std::ranges::count(commands::kCommandTable,
                       commands::SideEffect::MemoryWrite,
                       &commands::CommandRule::sideEffect) ==
        std::ssize(kMemoryWrites) + 1,
    "a new memory write must be checked against the idle switch-off hold "
    "rule in the IdleOffKeeper header");

/// The only source that may name them: the table of the rules.
constexpr char kRuleTable[] = "command_rules.hpp";

/// Expects the file to name none of them, unless it is the rule table.
// uses-cert: stamp GOLD 0E74-CAF0-5DE4-82CD
void expectNoMemoryWrite(const std::filesystem::path& path)
{
    if (path.filename() == kRuleTable) {
        return;
    }
    const std::string text = storage_test::textOf(path);
    for (const auto& [id, name] : kMemoryWrites) {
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
