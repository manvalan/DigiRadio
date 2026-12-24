// uses-cert: stamp-file GOLD 12ED-4CE9-2C66-322D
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
// uses-cert: stamp GOLD 7F4B-8C77-F2C7-3376
class FakeSpiHostApi final : public platform::ISpiHostApi {
public:
    /// Sets the host up, once.
    // uses-cert: stamp GOLD FA6B-6018-7FA4-CAA9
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
    // uses-cert: stamp GOLD 31FF-6D04-C45E-9895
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
    // uses-cert: stamp GOLD 38E2-2828-16C8-2026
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
    // uses-cert: stamp GOLD 7819-FF5A-68C2-12BF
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
    // uses-cert: stamp GOLD 4709-71DA-6E05-A265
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
    // uses-cert: stamp GOLD 6B19-6E8D-ED2F-5836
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
    // uses-cert: stamp GOLD B0D2-66FA-6723-A4A4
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
