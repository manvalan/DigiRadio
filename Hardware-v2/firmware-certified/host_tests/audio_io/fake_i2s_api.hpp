// uses-cert: stamp-file GOLD 1DAC-EB1D-9EED-08F9
/// @file
/// Test doubles of the I2S driver and of the start conditions.
#pragma once

#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "aio/i2s_api.hpp"
#include "aio/i2s_preconditions.hpp"
#include "aio/pcm_frame.hpp"
#include "core/power_epoch.hpp"
#include "core/quantity.hpp"

namespace aio_test {

/// I2S driver fake: it logs the calls and returns what the test scripted.
// uses-cert: stamp GOLD 5583-C11F-EA44-ED32
class FakeI2sApi final : public aio::II2sApi {
public:
    /// Names of the calls, oldest first.
    std::vector<std::string> calls;
    /// Configuration of the last successful open.
    std::optional<aio::I2sLinkConfig> opened;
    /// When set, open and the transfers fail with it.
    std::optional<aio::I2sError> failure;
    /// Hook that runs inside close.
    std::function<void()> onClose;
    /// Timeout of the last transfer.
    core::Delay<core::ms> lastTimeout{0};
    /// Frames that a transfer reports as moved.
    aio::FrameCount transferred{0};

    /// Records the configuration, or fails as scripted.
    // uses-cert: stamp GOLD E28B-910E-0570-D794
    [[nodiscard]] aio::I2sStatus open(
        const aio::I2sLinkConfig& config) override
    {
        calls.emplace_back("open");
        if (failure) {
            return std::unexpected(*failure);
        }
        opened = config;
        return {};
    }

    /// Records the call and runs the hook of the test.
    // uses-cert: stamp GOLD 3A6C-7B92-F3B5-8F52
    void close() override
    {
        calls.emplace_back("close");
        if (onClose) {
            onClose();
        }
    }

    /// Records the timeout and answers as scripted.
    // uses-cert: stamp GOLD DB81-8CD6-A06F-7387
    [[nodiscard]] aio::I2sResult<aio::FrameCount> write(
        std::span<const aio::PcmFrame>, core::Delay<core::ms> timeout) override
    {
        record("write", timeout);
        return answer();
    }

    /// Records the timeout and answers as scripted.
    // uses-cert: stamp GOLD 85D8-5517-1199-580B
    [[nodiscard]] aio::I2sResult<aio::FrameCount> read(
        std::span<aio::PcmFrame>, core::Delay<core::ms> timeout) override
    {
        record("read", timeout);
        return answer();
    }

private:
    /// Logs one transfer.
    // uses-cert: stamp GOLD 4C1B-DB7B-92F7-C60E
    void record(const std::string& name, core::Delay<core::ms> timeout)
    {
        calls.push_back(name);
        lastTimeout = timeout;
    }

    /// Outcome of a transfer as scripted.
    // uses-cert: stamp GOLD C270-0466-BA9F-3547
    [[nodiscard]] aio::I2sResult<aio::FrameCount> answer() const
    {
        if (failure) {
            return std::unexpected(*failure);
        }
        return transferred;
    }
};

/// Start conditions that a test sets directly. Both hold at first.
// uses-cert: stamp GOLD 4CF9-034F-95F8-C57D
class FakeI2sPreconditions final : public aio::II2sPreconditions {
public:
    /// Board option that the link reads.
    bool option = true;
    /// DSP state that the link reads.
    bool running = true;
    /// Power-up of the analog supply that the link reads.
    core::PowerEpoch epoch = core::PowerEpoch::first();

    /// The scripted board option.
    // uses-cert: stamp GOLD 05E8-3501-5E85-7A1B
    [[nodiscard]] bool optionEnabled() const override { return option; }

    /// The scripted DSP state.
    // uses-cert: stamp GOLD 95AB-840F-E84F-1685
    [[nodiscard]] bool dspRunning() const override { return running; }

    /// The scripted power-up.
    // uses-cert: stamp GOLD 70CB-3F04-9276-AC16
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return epoch;
    }
};

}  // namespace aio_test
