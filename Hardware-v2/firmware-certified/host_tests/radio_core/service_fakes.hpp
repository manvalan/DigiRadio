// uses-cert: stamp-file GOLD DB1E-A9CC-CF9D-FE8D
/// @file
/// Test doubles of the radio service: a chip that boots either band and
/// answers the tuners, the analog side and the watchdog.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <span>
#include <utility>

#include "boot_fakes.hpp"
#include "dab_test_constants.hpp"
#include "fm_test_constants.hpp"
#include "radio/alive.hpp"
#include "radio/analog_state.hpp"
#include "service_test_constants.hpp"
#include "tuner_test_constants.hpp"

namespace radio_test {

/// The boot chip, made to run the application that was loaded and to answer
/// the status and list queries of the tuners.
// uses-cert: stamp GOLD 2933-1F93-B18F-18F2
class ServiceChip final : public platform::ISpiDevice {
public:
    /// The inner chip must outlive this one.
    // uses-cert: stamp GOLD 83EB-CDB7-9E14-6244
    explicit ServiceChip(BootChip& inner) noexcept : inner_(inner) {}

    /// Every transfer, reads and writes.
    // uses-cert: stamp GOLD 32C3-DC48-71EB-9318
    [[nodiscard]] std::size_t transfers() const noexcept { return count_; }

    /// From now on the list says it is longer than one read can carry.
    // uses-cert: stamp GOLD 92CB-02E0-7C0A-2369
    void announceHugeList() noexcept { hugeList_ = true; }

    /// From now on every transfer fails, or goes through again.
    // uses-cert: stamp GOLD 5664-63A7-196F-334B
    void breakBus() noexcept { broken_ = true; }
    // uses-cert: stamp GOLD 0635-0469-3E99-6A44
    void repairBus() noexcept { broken_ = false; }

    /// Runs hook at every later transfer; an empty one stops.
    // uses-cert: stamp GOLD 1D00-93D8-C97F-3F38
    void duringTransfer(std::function<void()> hook)
    {
        hook_ = std::move(hook);
    }

    /// Forwards the transfer, then adds what a tuner expects.
    // uses-cert: stamp GOLD 3D94-8488-AB9B-AE67
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) override
    {
        watch(out, in.size());
        if (hook_) {
            hook_();
        }
        if (broken_) {
            return std::unexpected(platform::PlatformError::Timeout);
        }
        auto done = inner_.transfer(out, in);
        if (!in.empty()) {
            dress(in);
        }
        return done;
    }

private:
    // uses-cert: stamp GOLD C9A7-F904-9A88-3AAA
    void watch(std::span<const std::uint8_t> out, std::size_t wanted)
    {
        ++count_;
        if (wanted != 0) {
            return;
        }
        last_ = out.front();
        if (last_ == kSeenHostLoad) {
            // Pieces are padded to the same length: only the DAB image
            // has a byte past the end of the FM one.
            const bool dab = out[kLoadHeader + kFmSize] != 0;
            inner_.script().image = dab ? kRunsDab : kRunsFm;
        }
    }

    // uses-cert: stamp GOLD 5B58-BE09-4AE0-8483
    void dress(std::span<std::uint8_t> in) const
    {
        in[1] |= kStcBit;
        if (last_ == kSeenFmRsq) {
            copy(kRsqReply, in);
        }
        if (last_ == kSeenDigrad) {
            copy(kDigradReply, in);
        }
        if (last_ == kSeenServiceList) {
            describeList(in);
        }
    }

    // uses-cert: stamp GOLD 399F-33BF-2B42-6D91
    static void copy(std::span<const std::uint8_t> reply,
                     std::span<std::uint8_t> in)
    {
        std::ranges::copy(reply.first(std::min(reply.size(), in.size())),
                          in.begin());
    }

    // uses-cert: stamp GOLD 873D-4906-5575-2241
    void describeList(std::span<std::uint8_t> in) const
    {
        std::ranges::fill(in, std::uint8_t{0});
        if (hugeList_) {
            copy(kHugeListHead, in);
            return;
        }
        copy(kReplyHead, in);
        copy(kTwoServices, in.subspan(std::min(kReplyHead.size(), in.size())));
    }

    BootChip& inner_;
    std::size_t count_ = 0;
    std::uint8_t last_ = 0;
    bool hugeList_ = false;
    bool broken_ = false;
    std::function<void()> hook_;
};

/// Analog side that the test switches.
// uses-cert: stamp GOLD AEE4-C172-DD60-2F91
class FakeAnalog final : public radio::IAnalogState {
public:
    /// What the test set; on at the start.
    // uses-cert: stamp GOLD 4E39-771D-0998-4DB8
    [[nodiscard]] bool analogOn() const override { return on; }

    /// The power-ons the test counted.
    // uses-cert: stamp GOLD 67E1-9038-1547-686B
    [[nodiscard]] std::uint32_t powerCycles() const override
    {
        return cycles;
    }

    /// The state of the section.
    bool on = true;

    /// Power-ons so far.
    std::uint32_t cycles = 1;
};

/// Watchdog that counts.
// uses-cert: stamp GOLD A0B2-E73F-4A8B-5E23
class FakeAlive final : public radio::IAlive {
public:
    /// Counts the beat.
    // uses-cert: stamp GOLD C363-790A-2A06-6715
    void beat() override { ++beats; }

    /// Beats so far.
    std::size_t beats = 0;
};

}  // namespace radio_test
