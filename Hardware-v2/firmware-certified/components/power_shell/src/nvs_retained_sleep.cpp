// uses-cert: stamp-file GOLD 4D7A-F3F4-9504-DD6F
/// @file
/// Reads, writes and erasure of the reason of the return: every session is
/// closed on every path.
#include "power_shell/nvs_retained_sleep.hpp"

#include <array>
#include <cstdint>
#include <expected>
#include <vector>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/nvs_namespaces.hpp"
#include "core/little_endian.hpp"
#include "power_shell/power_shell_constants.hpp"

namespace power_shell {

namespace {

/// Where the number of the reason sits, after the magic.
constexpr std::size_t kReasonAt = sizeof(std::uint32_t);


}  // namespace

// uses-cert: stamp GOLD DB7D-AF32-74E8-6588
std::optional<power::RetainedSleep> NvsRetainedSleep::load()
{
    const auto session = nvs_.open(boot_shell::kPlatformNamespace,
                                   boot_shell::NvsAccess::ReadOnly);
    if (!session) {
        return std::nullopt;
    }
    std::array<std::uint8_t, kSleepReturnBytes> bytes{};
    const auto read = nvs_.getBlob(*session, kSleepReturnKey, bytes);
    nvs_.close(*session);
    if (!read || *read != bytes.size()) {
        return std::nullopt;
    }
    return power::RetainedSleep{core::readU32Le(bytes, 0),
                                bytes[kReasonAt]};
}

// uses-cert: stamp GOLD B1C4-B838-0490-CF42
platform::PlatformStatus NvsRetainedSleep::save(
    const power::RetainedSleep& kept)
{
    const auto session = nvs_.open(boot_shell::kPlatformNamespace,
                                   boot_shell::NvsAccess::ReadWrite);
    if (!session) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    std::vector<std::uint8_t> bytes;
    core::appendU32Le(bytes, kept.magic);
    bytes.push_back(kept.value);
    const bool stored =
        nvs_.setBlob(*session, kSleepReturnKey, bytes).has_value() &&
        nvs_.commit(*session).has_value();
    nvs_.close(*session);
    if (!stored) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return {};
}

// uses-cert: stamp GOLD 5DED-B8FD-9839-6EB7
platform::PlatformStatus NvsRetainedSleep::clear()
{
    const auto session = nvs_.open(boot_shell::kPlatformNamespace,
                                   boot_shell::NvsAccess::ReadWrite);
    if (!session) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    const auto erased = nvs_.eraseKey(*session, kSleepReturnKey);
    const bool absent =
        !erased && erased.error() == boot_shell::kEspErrNvsNotFound;
    const bool cleared =
        absent || (erased.has_value() && nvs_.commit(*session).has_value());
    nvs_.close(*session);
    if (!cleared) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return {};
}

}  // namespace power_shell
