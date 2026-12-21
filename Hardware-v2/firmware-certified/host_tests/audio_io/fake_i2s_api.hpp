// uses-cert: stamp-file GOLD 4D42-61A7-D467-BD88
/// @file
/// Test doubles of the I2S driver and of the start conditions.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "aio/i2s_api.hpp"
#include "aio/i2s_preconditions.hpp"
#include "core/quantity.hpp"

namespace aio_test {

/// I2S driver fake: it logs the calls and returns what the test scripted.
// uses-cert: stamp GOLD 61F1-DB35-24A6-3615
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
    /// Samples that a transfer reports as moved.
    std::size_t transferred = 0;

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
    // uses-cert: stamp GOLD 67AD-2D9C-7EBC-0E1C
    [[nodiscard]] aio::I2sResult<std::size_t> write(
        std::span<const std::int32_t>, core::Delay<core::ms> timeout) override
    {
        record("write", timeout);
        return answer();
    }

    /// Records the timeout and answers as scripted.
    // uses-cert: stamp GOLD 2139-ACEF-3F7E-CD8C
    [[nodiscard]] aio::I2sResult<std::size_t> read(
        std::span<std::int32_t>, core::Delay<core::ms> timeout) override
    {
        record("read", timeout);
        return answer();
    }

private:
    /// Logs one transfer.
    // uses-cert: stamp GOLD 674B-0798-396B-66C7
    void record(const std::string& name, core::Delay<core::ms> timeout)
    {
        calls.push_back(name);
        lastTimeout = timeout;
    }

    /// Outcome of a transfer as scripted.
    // uses-cert: stamp GOLD 4AD9-11AA-E873-69C0
    [[nodiscard]] aio::I2sResult<std::size_t> answer() const
    {
        if (failure) {
            return std::unexpected(*failure);
        }
        return transferred;
    }
};

/// Start conditions that a test sets directly. Both hold at first.
// uses-cert: stamp GOLD 1A22-809C-083C-EF25
class FakeI2sPreconditions final : public aio::II2sPreconditions {
public:
    /// Board option that the link reads.
    bool option = true;
    /// DSP state that the link reads.
    bool running = true;

    /// The scripted board option.
    // uses-cert: stamp GOLD 328F-F29C-6EF6-86D4
    [[nodiscard]] bool optionEnabled() const override { return option; }

    /// The scripted DSP state.
    // uses-cert: stamp GOLD 238A-1DE3-E98F-8614
    [[nodiscard]] bool dspRunning() const override { return running; }
};

}  // namespace aio_test
