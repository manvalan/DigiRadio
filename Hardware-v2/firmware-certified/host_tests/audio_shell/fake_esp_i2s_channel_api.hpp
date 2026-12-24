// uses-cert: stamp-file GOLD 9F1B-FECF-8F41-DBFB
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
// uses-cert: stamp GOLD 8BE6-F163-695C-9761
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
    // uses-cert: stamp GOLD F3D8-73FB-CB8E-47C0
    [[nodiscard]] aio_shell::EspResult<void> newSlaveChannel() override
    {
        return step("new");
    }

    /// Records the direction and keeps the configuration.
    // uses-cert: stamp GOLD 1D55-6ECF-DB70-6B84
    [[nodiscard]] aio_shell::EspResult<void> initStd(
        aio_shell::I2sDirection direction,
        const aio::I2sLinkConfig& wanted) override
    {
        keep(wanted);
        return step("init " + nameOf(direction));
    }

    /// Records the start of one channel.
    // uses-cert: stamp GOLD CA07-84FF-64B8-573D
    [[nodiscard]] aio_shell::EspResult<void> enable(
        aio_shell::I2sDirection direction) override
    {
        return step("enable " + nameOf(direction));
    }

    /// Records the stop of one channel.
    // uses-cert: stamp GOLD 17CE-F384-92AC-8183
    void disable(aio_shell::I2sDirection direction) override
    {
        calls.push_back("disable " + nameOf(direction));
    }

    /// Records the removal of one channel.
    // uses-cert: stamp GOLD 60A0-270B-DDDE-DFEF
    void deleteChannel(aio_shell::I2sDirection direction) override
    {
        calls.push_back("delete " + nameOf(direction));
    }

    /// Records the timeout and answers as scripted.
    // uses-cert: stamp GOLD 1132-0C54-9681-64FF
    [[nodiscard]] aio_shell::EspResult<core::Size<core::bytes>> read(
        std::span<aio::PcmFrame>, core::Delay<core::ms> timeout) override
    {
        noteTimeout(timeout);
        return transfer("read");
    }

    /// Records the timeout and answers as scripted.
    // uses-cert: stamp GOLD 4277-7884-B33F-4B6C
    [[nodiscard]] aio_shell::EspResult<core::Size<core::bytes>> write(
        std::span<const aio::PcmFrame>, core::Delay<core::ms> timeout) override
    {
        noteTimeout(timeout);
        return transfer("write");
    }

private:
    /// Short name of a direction in the log.
    // uses-cert: stamp GOLD 631F-ABBA-1375-7B94
    [[nodiscard]] static std::string nameOf(aio_shell::I2sDirection direction)
    {
        return direction == aio_shell::I2sDirection::Transmit ? "tx" : "rx";
    }

    /// Logs one step and fails it when scripted.
    // uses-cert: stamp GOLD D137-80E6-D9D9-1FFD
    [[nodiscard]] aio_shell::EspResult<void> step(const std::string& name)
    {
        calls.push_back(name);
        if (failures.contains(name)) {
            return std::unexpected(failures.at(name));
        }
        return {};
    }

    /// Keeps the configuration that a channel was set up with.
    // uses-cert: stamp GOLD 8DA2-9EF3-305F-FA54
    void keep(const aio::I2sLinkConfig& wanted) { config = wanted; }

    /// Keeps the timeout of a transfer.
    // uses-cert: stamp GOLD D9F4-FB47-A16E-D6A8
    void noteTimeout(core::Delay<core::ms> timeout) { lastTimeout = timeout; }

    /// Logs one transfer and answers as scripted.
    // uses-cert: stamp GOLD 4778-6F59-45E6-D0AB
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
