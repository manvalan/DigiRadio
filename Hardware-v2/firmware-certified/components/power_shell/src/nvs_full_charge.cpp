// uses-cert: stamp-file GOLD D83C-69F4-2DEF-A0DA
/// @file
/// Reads and writes of the full charge: every session is closed on every
/// path.
#include "power_shell/nvs_full_charge.hpp"

#include <array>
#include <cstdint>
#include <limits>
#include <vector>

#include "boot_shell/nvs_namespaces.hpp"
#include "core/little_endian.hpp"
#include "power_shell/power_shell_constants.hpp"

namespace power_shell {

namespace {

/// The stored bytes as a full charge; nothing when they are not one.
// uses-cert: stamp GOLD 2FCE-2B8A-2A0B-F535
std::optional<power::FullCharge> fullOf(
    std::span<const std::uint8_t> bytes) noexcept
{
    const std::uint32_t raw = core::readU32Le(bytes, 0);
    if (raw > std::numeric_limits<power::StateOfCharge::Rep>::max()) {
        return std::nullopt;
    }
    return power::FullCharge::make(power::StateOfCharge{
        static_cast<power::StateOfCharge::Rep>(raw)});
}

}  // namespace

// uses-cert: stamp GOLD 020A-0FA6-B421-897C
std::optional<power::FullCharge> NvsFullCharge::load()
{
    const auto session = nvs_.open(boot_shell::kPlatformNamespace,
                                   boot_shell::NvsAccess::ReadOnly);
    if (!session) {
        return std::nullopt;
    }
    std::array<std::uint8_t, sizeof(std::uint32_t)> bytes{};
    const auto read = nvs_.getBlob(*session, kFullChargeKey, bytes);
    nvs_.close(*session);
    if (!read || *read != bytes.size()) {
        return std::nullopt;
    }
    return fullOf(bytes);
}

// uses-cert: stamp GOLD 60E1-E93F-AF2C-5120
platform::PlatformStatus NvsFullCharge::save(power::FullCharge full)
{
    const auto session = nvs_.open(boot_shell::kPlatformNamespace,
                                   boot_shell::NvsAccess::ReadWrite);
    if (!session) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    std::vector<std::uint8_t> bytes;
    core::appendU32Le(bytes, full.soc().value());
    const bool stored =
        nvs_.setBlob(*session, kFullChargeKey, bytes).has_value() &&
        nvs_.commit(*session).has_value();
    nvs_.close(*session);
    if (!stored) {
        return std::unexpected(platform::PlatformError::Driver);
    }
    return {};
}

}  // namespace power_shell
