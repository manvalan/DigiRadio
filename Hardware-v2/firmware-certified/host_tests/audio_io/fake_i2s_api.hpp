// uses-cert: stamp-file GOLD 6AA7-F337-8655-C19B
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
// uses-cert: stamp GOLD AAF0-C922-4B36-898D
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
    /// Hook that runs inside each transfer, to hold it in the driver.
    std::function<void()> onTransfer;
    /// Timeout of the last transfer.
    core::Delay<core::ms> lastTimeout{0};
    /// Frames that a transfer reports as moved.
    aio::FrameCount transferred{0};

    /// Records the configuration, or fails as scripted.
    // uses-cert: stamp GOLD BF6A-E3B1-1D38-1A61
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
    // uses-cert: stamp GOLD 3CE3-9FF0-B256-288F
    void close() override
    {
        calls.emplace_back("close");
        if (onClose) {
            onClose();
        }
    }

    /// Records the timeout and answers as scripted.
    // uses-cert: stamp GOLD ADCF-90C4-39E5-7C5B
    [[nodiscard]] aio::I2sResult<aio::FrameCount> write(
        std::span<const aio::PcmFrame>, core::Delay<core::ms> timeout) override
    {
        record("write", timeout);
        return answer();
    }

    /// Records the timeout and answers as scripted.
    // uses-cert: stamp GOLD 34E8-F0FE-432F-F1A6
    [[nodiscard]] aio::I2sResult<aio::FrameCount> read(
        std::span<aio::PcmFrame>, core::Delay<core::ms> timeout) override
    {
        record("read", timeout);
        return answer();
    }

private:
    /// Logs one transfer.
    // uses-cert: stamp GOLD ED3D-82A0-AAF7-A943
    void record(const std::string& name, core::Delay<core::ms> timeout)
    {
        calls.push_back(name);
        lastTimeout = timeout;
        if (onTransfer) {
            onTransfer();
        }
    }

    /// Outcome of a transfer as scripted.
    // uses-cert: stamp GOLD 77D3-C018-4CBA-3758
    [[nodiscard]] aio::I2sResult<aio::FrameCount> answer() const
    {
        if (failure) {
            return std::unexpected(*failure);
        }
        return transferred;
    }
};

/// Start conditions that a test sets directly. Both hold at first.
// uses-cert: stamp GOLD 7F2D-6686-71D7-C621
class FakeI2sPreconditions final : public aio::II2sPreconditions {
public:
    /// Board option that the link reads.
    bool option = true;
    /// DSP state that the link reads.
    bool running = true;
    /// Power-up of the analog supply that the link reads.
    core::PowerEpoch epoch = core::PowerEpoch::first();

    /// The scripted board option.
    // uses-cert: stamp GOLD 328F-F29C-6EF6-86D4
    [[nodiscard]] bool optionEnabled() const override { return option; }

    /// The scripted DSP state.
    // uses-cert: stamp GOLD 238A-1DE3-E98F-8614
    [[nodiscard]] bool dspRunning() const override { return running; }

    /// The scripted power-up.
    // uses-cert: stamp GOLD D87D-8AA1-9ABE-6219
    [[nodiscard]] core::PowerEpoch powerEpoch() const override
    {
        return epoch;
    }
};

}  // namespace aio_test
