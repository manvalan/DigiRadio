// uses-cert: stamp-file GOLD 9045-BF55-2019-C8E0
/// @file
/// Test doubles of the radio service: a chip that boots either band and
/// answers the tuners, the analog side and the watchdog.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>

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
// uses-cert: stamp GOLD F4A0-A588-F445-EC1F
class ServiceChip final : public platform::ISpiDevice {
public:
    /// The inner chip must outlive this one.
    // uses-cert: stamp GOLD 83EB-CDB7-9E14-6244
    explicit ServiceChip(BootChip& inner) noexcept : inner_(inner) {}

    /// Every transfer, reads and writes.
    // uses-cert: stamp GOLD 32C3-DC48-71EB-9318
    [[nodiscard]] std::size_t transfers() const noexcept { return count_; }

    /// Forwards the transfer, then adds what a tuner expects.
    // uses-cert: stamp GOLD 432C-BCDF-4026-A626
    [[nodiscard]] platform::PlatformResult<std::size_t> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) override
    {
        watch(out, in.size());
        auto done = inner_.transfer(out, in);
        if (!in.empty()) {
            dress(in);
        }
        return done;
    }

private:
    // uses-cert: stamp GOLD 7750-7B72-5A33-0E21
    void watch(std::span<const std::uint8_t> out, std::size_t wanted)
    {
        ++count_;
        if (wanted != 0) {
            return;
        }
        last_ = out.front();
        if (last_ == kSeenHostLoad) {
            const bool dab = out.size() == kDabSize + kLoadHeader;
            inner_.script().image = dab ? kRunsDab : kRunsFm;
        }
    }

    // uses-cert: stamp GOLD 9BD9-63A4-7623-2EE8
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
            copyList(in);
        }
    }

    // uses-cert: stamp GOLD 399F-33BF-2B42-6D91
    static void copy(std::span<const std::uint8_t> reply,
                     std::span<std::uint8_t> in)
    {
        std::ranges::copy(reply.first(std::min(reply.size(), in.size())),
                          in.begin());
    }

    // uses-cert: stamp GOLD 8FAB-4BF8-6544-6670
    static void copyList(std::span<std::uint8_t> in)
    {
        std::ranges::fill(in, std::uint8_t{0});
        copy(kReplyHead, in);
        copy(kTwoServices, in.subspan(std::min(kReplyHead.size(), in.size())));
    }

    BootChip& inner_;
    std::size_t count_ = 0;
    std::uint8_t last_ = 0;
};

/// Analog side that the test switches.
// uses-cert: stamp GOLD D5BC-F24F-FB1A-F2CD
class FakeAnalog final : public radio::IAnalogState {
public:
    /// What the test set; on at the start.
    // uses-cert: stamp GOLD 4E39-771D-0998-4DB8
    [[nodiscard]] bool analogOn() const override { return on; }

    /// The state of the section.
    bool on = true;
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
