// uses-cert: stamp-file GOLD 1D27-E4D2-80B3-D7DD
/// @file
/// Test double of the SPI host driver. It refuses what ESP-IDF refuses and
/// is NOT safe across tasks, so that TSan sees an unlocked owner.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "platform/byte_count.hpp"
#include "platform/spi_host_api.hpp"

namespace platform_test {

/// Records every call. A device that was added before the last
/// initialization no longer exists.
// uses-cert: stamp GOLD BFA9-12F6-E209-C35A
class FakeSpiHostApi final : public platform::ISpiHostApi {
public:
    /// Sets the host up, once.
    // uses-cert: stamp GOLD 26CE-B7A1-43A6-AF5E
    [[nodiscard]] platform::PlatformStatus initialize(
        const platform::SpiBusSetup& setup) override
    {
        const auto done = record("init");
        if (done && up) {
            return std::unexpected(platform::PlatformError::Driver);
        }
        if (done) {
            up = true;
            lastSetup = setup;
        }
        return done;
    }

    /// Releases the host, refused while a device is added.
    // uses-cert: stamp GOLD 67C5-77A1-09E4-EA92
    [[nodiscard]] platform::PlatformStatus release() override
    {
        const auto done = record("free");
        if (done && (!up || !devices.empty())) {
            return std::unexpected(platform::PlatformError::Driver);
        }
        if (done) {
            up = false;
        }
        return done;
    }

    /// Adds a device under a new id.
    // uses-cert: stamp GOLD FD5F-DF29-E165-979C
    [[nodiscard]] platform::PlatformResult<platform::SpiHandleId> addDevice(
        const platform::SpiDeviceConfig& config) override
    {
        const auto done =
            record("add " + std::to_string(config.cs.value()));
        if (!done || !up) {
            return std::unexpected(platform::PlatformError::Driver);
        }
        const auto id = static_cast<std::uint8_t>(calls.size());
        devices.emplace(id, config);
        return platform::SpiHandleId{id};
    }

    /// Removes an added device.
    // uses-cert: stamp GOLD 2978-891E-5A23-9130
    [[nodiscard]] platform::PlatformStatus removeDevice(
        platform::SpiHandleId device) override
    {
        const auto done = record("remove");
        if (done && devices.erase(device.value()) == 0) {
            return std::unexpected(platform::PlatformError::Driver);
        }
        return done;
    }

    /// Answers all ones, and notes the chip select.
    // uses-cert: stamp GOLD B32D-DCC5-0B3D-707E
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> transfer(
        platform::SpiHandleId device, const platform::SpiFrame& frame) override
    {
        const auto found = devices.find(device.value());
        if (!up || found == devices.end()) {
            return std::unexpected(platform::PlatformError::Driver);
        }
        frames.push_back(found->second.cs.value());
        std::ranges::fill(frame.in, static_cast<std::uint8_t>(~0U));
        return platform::byteCount(frame.in.size());
    }

    /// Calls made of one name.
    // uses-cert: stamp GOLD 496D-BE8D-F7E5-4337
    [[nodiscard]] std::size_t count(const std::string& call) const
    {
        return static_cast<std::size_t>(std::ranges::count(calls, call));
    }

    /// Every setup call, in order.
    std::vector<std::string> calls;
    /// Chip select of every frame moved.
    std::vector<std::uint8_t> frames;
    /// Devices added now.
    std::map<std::uint8_t, platform::SpiDeviceConfig> devices;
    /// Whether the host is initialized.
    bool up = false;
    /// Setup of the last initialization.
    std::optional<platform::SpiBusSetup> lastSetup;
    /// Call that fails while set.
    std::optional<std::string> failing;

private:
    /// Notes a call and fails it when asked.
    // uses-cert: stamp GOLD FE76-7F0D-3E6F-DDB9
    [[nodiscard]] platform::PlatformStatus record(const std::string& call)
    {
        calls.push_back(call);
        if (failing == call) {
            return std::unexpected(platform::PlatformError::Driver);
        }
        return {};
    }
};

}  // namespace platform_test
