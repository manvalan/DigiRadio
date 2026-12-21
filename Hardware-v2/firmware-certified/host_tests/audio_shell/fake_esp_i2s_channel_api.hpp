// uses-cert: stamp-file GOLD BFD5-5C68-7BAC-2BD0
/// @file
/// Test double of the I2S channel seam.
#pragma once

#include <map>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "audio_shell/esp_i2s_channel_api.hpp"
#include "core/quantity.hpp"

namespace aio_shell_test {

/// Logs the calls and fails the steps that a test names.
// uses-cert: stamp GOLD D4A4-37A2-BEAA-1B05
class FakeEspI2sChannelApi final : public aio_shell::IEspI2sChannelApi {
public:
    /// Names of the calls, oldest first.
    std::vector<std::string> calls;
    /// Code returned by each step that must fail, by its logged name.
    std::map<std::string, aio_shell::EspCode> failures;
    /// Configuration of the last channel set up.
    std::optional<aio::I2sLinkConfig> config;
    /// Timeout of the last transfer.
    core::Delay<core::ms> lastTimeout{0};
    /// Bytes that a transfer reports as moved.
    core::Size<core::bytes> movedBytes{0};

    /// Records the creation of the pair.
    // uses-cert: stamp GOLD 979A-F7F7-4C21-CA32
    [[nodiscard]] aio_shell::EspResult<void> newSlaveChannel() override
    {
        return step("new");
    }

    /// Records the direction and keeps the configuration.
    // uses-cert: stamp GOLD 34D9-1F23-0942-4712
    [[nodiscard]] aio_shell::EspResult<void> initStd(
        aio_shell::I2sDirection direction,
        const aio::I2sLinkConfig& wanted) override
    {
        keep(wanted);
        return step("init " + nameOf(direction));
    }

    /// Records the start of one channel.
    // uses-cert: stamp GOLD F342-DB7E-E658-0C9E
    [[nodiscard]] aio_shell::EspResult<void> enable(
        aio_shell::I2sDirection direction) override
    {
        return step("enable " + nameOf(direction));
    }

    /// Records the stop of one channel.
    // uses-cert: stamp GOLD D592-6179-7FFE-8508
    void disable(aio_shell::I2sDirection direction) override
    {
        calls.push_back("disable " + nameOf(direction));
    }

    /// Records the removal of one channel.
    // uses-cert: stamp GOLD A35F-B1C8-E5B6-9B46
    void deleteChannel(aio_shell::I2sDirection direction) override
    {
        calls.push_back("delete " + nameOf(direction));
    }

    /// Records the timeout and answers as scripted.
    // uses-cert: stamp GOLD CFA6-1373-FBEE-2DAE
    [[nodiscard]] aio_shell::EspResult<core::Size<core::bytes>> read(
        std::span<aio::PcmFrame>, core::Delay<core::ms> timeout) override
    {
        noteTimeout(timeout);
        return transfer("read");
    }

    /// Records the timeout and answers as scripted.
    // uses-cert: stamp GOLD 696A-6725-1638-4E6F
    [[nodiscard]] aio_shell::EspResult<core::Size<core::bytes>> write(
        std::span<const aio::PcmFrame>, core::Delay<core::ms> timeout) override
    {
        noteTimeout(timeout);
        return transfer("write");
    }

private:
    /// Short name of a direction in the log.
    // uses-cert: stamp GOLD 725D-C170-BC9C-C26E
    [[nodiscard]] static std::string nameOf(aio_shell::I2sDirection direction)
    {
        return direction == aio_shell::I2sDirection::Transmit ? "tx" : "rx";
    }

    /// Logs one step and fails it when scripted.
    // uses-cert: stamp GOLD A50F-70A2-9017-4BD8
    [[nodiscard]] aio_shell::EspResult<void> step(const std::string& name)
    {
        calls.push_back(name);
        if (failures.contains(name)) {
            return std::unexpected(failures.at(name));
        }
        return {};
    }

    /// Keeps the configuration that a channel was set up with.
    // uses-cert: stamp GOLD C43B-E3ED-A0C4-95C8
    void keep(const aio::I2sLinkConfig& wanted) { config = wanted; }

    /// Keeps the timeout of a transfer.
    // uses-cert: stamp GOLD ED90-5403-AC46-C76C
    void noteTimeout(core::Delay<core::ms> timeout) { lastTimeout = timeout; }

    /// Logs one transfer and answers as scripted.
    // uses-cert: stamp GOLD 133B-F75A-A445-44D8
    [[nodiscard]] aio_shell::EspResult<core::Size<core::bytes>> transfer(
        const std::string& name)
    {
        const auto outcome = step(name);
        if (!outcome) {
            return std::unexpected(outcome.error());
        }
        return movedBytes;
    }
};

}  // namespace aio_shell_test
