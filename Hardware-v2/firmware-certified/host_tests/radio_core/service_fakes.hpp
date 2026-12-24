// uses-cert: stamp-file GOLD C05E-3C42-4741-3EE9
/// @file
/// Test doubles of the radio service: a chip that boots either band and
/// answers the tuners, the analog side and the watchdog.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "boot_fakes.hpp"
#include "dab_test_constants.hpp"
#include "fake_air.hpp"
#include "fm_test_constants.hpp"
#include "radio/alive.hpp"
#include "radio/analog_state.hpp"
#include "service_test_constants.hpp"
#include "tuner_test_constants.hpp"

namespace radio_test {

/// What the chip adds to a reply for the tuners.
// uses-cert: stamp GOLD E9CF-45B6-24DA-9BF2
class ChipReplies {
public:
    /// From now on the list says it is longer than one read can carry.
    // uses-cert: stamp GOLD 0694-1A1A-9FB3-E0BA
    void announceHugeList() noexcept { hugeList_ = true; }

    /// From now on the chip says a new service list is ready, once.
    // uses-cert: stamp GOLD 8B4A-375D-F28A-C318
    void announceList() noexcept { listNews_ = true; }

    /// From now on no tune ever ends: STCINT stays low.
    // uses-cert: stamp GOLD E9BF-400B-A70C-F739
    void withholdStc() noexcept { stc_ = 0; }

    /// The station of these chip units is strong and this many FREQOFF
    /// steps off.
    // uses-cert: stamp GOLD 3E73-0A80-AB16-200A
    void hearStation(std::uint16_t units, std::int8_t steps)
    {
        stations_[units] = steps;
    }

    /// From now on every command of this opcode answers these bytes.
    // uses-cert: stamp GOLD C9A1-D282-17C7-F110
    void answerWith(std::uint8_t opcode,
                    std::span<const std::uint8_t> reply)
    {
        canned_[opcode].assign(reply.begin(), reply.end());
    }

    /// The programmed bands, when a test sets them.
    // uses-cert: stamp GOLD 2FCA-7A30-43FD-7D54
    [[nodiscard]] FakeAir& air() noexcept { return air_; }

    /// Notes which channel was tuned.
    // uses-cert: stamp GOLD AED7-7703-69A7-A194
    void tuned(std::uint16_t units)
    {
        const auto found = stations_.find(units);
        steps_.reset();
        if (found != stations_.end()) {
            steps_ = found->second;
        }
    }

    /// Adds to a reply what a tuner expects after this command.
    // uses-cert: stamp GOLD EBF4-8BB4-50F4-89A4
    void dress(std::uint8_t last, std::span<std::uint8_t> in)
    {
        in[1] |= stc_;
        if (air_.answer(last, in)) {
            return;
        }
        if (last == kSeenFmRsq) {
            tellSignal(in);
        }
        if (const auto found = canned_.find(last); found != canned_.end()) {
            copy(found->second, in);
        }
        if (last == kSeenDigrad) {
            copy(kDigradReply, in);
        }
        if (last == kSeenEvents) {
            tellNews(in);
        }
        if (last == kSeenServiceList) {
            describeList(in);
        }
    }

private:
    /// The signal of the tuned channel: the canned weak one unless the
    /// station was set.
    // uses-cert: stamp GOLD 37BE-3BE7-43D2-DCB4
    void tellSignal(std::span<std::uint8_t> in) const
    {
        auto reply = kRsqReply;
        if (steps_) {
            reply[kRsqStepsAt] = static_cast<std::uint8_t>(*steps_);
            reply[kRsqStrengthAt] = kStrongRssi;
            reply[kRsqNoiseAt] = kStrongSnr;
        }
        copy(reply, in);
    }

    // uses-cert: stamp GOLD 181F-E1EA-1CED-193F
    void tellNews(std::span<std::uint8_t> in)
    {
        std::ranges::fill(in, std::uint8_t{0});
        const std::span head{kReplyHead};
        copy(head, in);
        if (in.size() > head.size()) {
            in[head.size()] = listNews_ ? kListNewsBit : 0;
            listNews_ = false;
        }
    }

    // uses-cert: stamp GOLD A361-C277-30A5-4CE7
    static void copy(std::span<const std::uint8_t> reply,
                     std::span<std::uint8_t> in)
    {
        std::ranges::copy(reply.first(std::min(reply.size(), in.size())),
                          in.begin());
    }

    // uses-cert: stamp GOLD B422-84D4-C10C-6A8F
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

    FakeAir air_;
    std::uint8_t stc_ = kStcBit;
    bool hugeList_ = false;
    bool listNews_ = false;
    std::map<std::uint16_t, std::int8_t> stations_;
    std::optional<std::int8_t> steps_;
    std::map<std::uint8_t, std::vector<std::uint8_t>> canned_;
};

/// The boot chip, made to run the application that was loaded and to answer
/// the status and list queries of the tuners.
// uses-cert: stamp GOLD 5450-1101-FF19-8824
class ServiceChip final : public platform::ISpiDevice {
public:
    /// The inner chip must outlive this one.
    // uses-cert: stamp GOLD 0FB2-2DCC-077A-D49D
    explicit ServiceChip(BootChip& inner) noexcept : inner_(inner) {}

    /// Every transfer, reads and writes.
    // uses-cert: stamp GOLD EF91-37CE-E07F-75F6
    [[nodiscard]] std::size_t transfers() const noexcept { return count_; }

    /// The last FM or DAB tune command written.
    // uses-cert: stamp GOLD E4DF-30A6-7DFA-C86B
    [[nodiscard]] const std::vector<std::uint8_t>& tune() const noexcept
    {
        return tune_;
    }

    /// What the chip answers to the tuners.
    // uses-cert: stamp GOLD 82FC-E83E-521C-FB3E
    [[nodiscard]] ChipReplies& replies() noexcept { return replies_; }

    /// From now on every transfer fails, or goes through again.
    // uses-cert: stamp GOLD 326C-23B4-DC2E-ABFB
    void breakBus() noexcept { broken_ = true; }
    /// Undoes breakBus.
    // uses-cert: stamp GOLD 3984-CDBB-A935-F110
    void repairBus() noexcept { broken_ = false; }

    /// Runs hook at every later transfer; an empty one stops.
    // uses-cert: stamp GOLD 3D81-22EF-0E42-5579
    void duringTransfer(std::function<void()> hook)
    {
        hook_ = std::move(hook);
    }

    /// Forwards the transfer, then adds what a tuner expects.
    // uses-cert: stamp GOLD D0D2-1A3F-0376-4CE8
    [[nodiscard]] platform::PlatformResult<core::Size<core::bytes>> transfer(
        std::span<const std::uint8_t> out,
        std::span<std::uint8_t> in) override
    {
        watch(out, in.size());
        if (broken_) {
            return std::unexpected(platform::PlatformError::Timeout);
        }
        auto done = inner_.transfer(out, in);
        if (!in.empty()) {
            replies_.dress(last_, in);
        }
        return done;
    }

private:
    // uses-cert: stamp GOLD 365A-E304-BAF0-7823
    void watch(std::span<const std::uint8_t> out, std::size_t wanted)
    {
        ++count_;
        if (wanted == 0) {
            note(out);
        }
        if (hook_) {
            hook_();
        }
    }

    /// Keeps the command written, and which image was loaded.
    // uses-cert: stamp GOLD A7F0-9F3E-C47A-2192
    void note(std::span<const std::uint8_t> out)
    {
        last_ = out.front();
        replies_.air().note(out);
        if (last_ == kSeenFmTune || last_ == kSeenDabTune) {
            tune_.assign(out.begin(), out.end());
        }
        if (last_ == kSeenFmTune) {
            replies_.tuned(static_cast<std::uint16_t>(
                out[kTuneLowAt] | (out[kTuneHighAt] << kByteBits)));
        }
        if (last_ == kSeenHostLoad) {
            // Pieces are padded to the same length: only the DAB image
            // has a byte past the end of the FM one.
            const bool dab = out[kLoadHeader + kFmSize] != 0;
            inner_.script().image = dab ? kRunsDab : kRunsFm;
        }
    }

    BootChip& inner_;
    std::size_t count_ = 0;
    std::uint8_t last_ = 0;
    bool broken_ = false;
    ChipReplies replies_;
    std::function<void()> hook_;
    std::vector<std::uint8_t> tune_;
};

/// Analog side that the test switches.
// uses-cert: stamp GOLD 3D60-E430-82FF-D39F
class FakeAnalog final : public radio::IAnalogState {
public:
    /// What the test set; on at the start.
    // uses-cert: stamp GOLD E806-8B16-EF3C-1349
    [[nodiscard]] bool analogOn() const override { return on; }

    /// The power-ons the test counted.
    // uses-cert: stamp GOLD 429B-11C1-3E89-7EA4
    [[nodiscard]] core::PowerEpoch powerCycles() const override
    {
        return cycles;
    }

    /// The state of the section.
    bool on = true;

    /// Power-ons so far.
    core::PowerEpoch cycles = core::PowerEpoch::first().next();
};

/// Watchdog that counts.
// uses-cert: stamp GOLD C687-DD6A-7088-D7A4
class FakeAlive final : public radio::IAlive {
public:
    /// Counts the beat.
    // uses-cert: stamp GOLD 9490-39AE-E3DA-83F8
    void beat() override { ++beats; }

    /// Beats so far.
    std::size_t beats = 0;
};

}  // namespace radio_test
