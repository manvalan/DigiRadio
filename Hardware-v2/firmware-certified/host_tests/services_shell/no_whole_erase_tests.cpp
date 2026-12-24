// uses-cert: stamp-file GOLD F74A-F838-334E-12BE
/// @file
/// The firmware sources never wipe a whole NVS namespace or partition, so
/// no path (BLE reset, recovery, credential removal) can wipe dr_svc.
#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <vector>

#include "services_shell_test_constants.hpp"

namespace {

using services_shell_test::kSourceEndings;
using services_shell_test::kWholeEraseCalls;

/// True when the path names a C++ source or header.
// uses-cert: stamp GOLD D337-2CB8-32F7-ED33
bool isSource(const std::filesystem::path& path)
{
    const std::string ending = path.extension().string();
    return std::ranges::find(kSourceEndings, ending) != kSourceEndings.end();
}

/// The whole text of the file.
// uses-cert: stamp GOLD 1B98-3A06-6B89-DB96
std::string textOf(const std::filesystem::path& path)
{
    std::ifstream file(path);
    return {std::istreambuf_iterator<char>(file),
            std::istreambuf_iterator<char>()};
}

/// Adds to found the sources under root that name a whole-erase call.
// uses-cert: stamp GOLD EA08-A016-379C-A889
void collectWholeErases(const std::filesystem::path& root,
                        std::vector<std::string>& found)
{
    for (const auto& entry :
         std::filesystem::recursive_directory_iterator(root)) {
        if (!entry.is_regular_file() || !isSource(entry.path())) {
            continue;
        }
        const std::string text = textOf(entry.path());
        for (std::string_view call : kWholeEraseCalls) {
            if (text.find(call) != std::string::npos) {
                found.push_back(entry.path().string());
            }
        }
    }
}

/// The sources of the components and of main that name a whole erase.
// uses-cert: stamp GOLD 4264-70C4-E235-996D
std::vector<std::string> sourcesNamingAWholeErase()
{
    std::vector<std::string> found;
    const std::filesystem::path components(DIGIRADIO_COMPONENTS_DIR);
    collectWholeErases(components, found);
    collectWholeErases(components.parent_path() / "main", found);
    return found;
}

}  // namespace

/// The scan sees the sources: the adapter of the services is among them.
// uses-cert: stamp GOLD 2435-172E-9E3B-F03F
TEST(NoWholeEraseTest, TheScanReadsTheSources)
{
    const std::filesystem::path root(DIGIRADIO_COMPONENTS_DIR);
    EXPECT_TRUE(std::filesystem::exists(
        root / "services_shell" / "src" / "nvs_services_store.cpp"));
}

/// No firmware source names a call that wipes a namespace or the partition.
// uses-cert: stamp GOLD B5E3-1A23-0286-1DDB
TEST(NoWholeEraseTest, NoSourceWipesANamespace)
{
    EXPECT_EQ(sourcesNamingAWholeErase(), std::vector<std::string>{});
}
