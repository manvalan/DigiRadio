// uses-cert: stamp-file GOLD 4F9F-5FD6-D589-249E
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
// uses-cert: stamp GOLD 2881-D889-77B0-19FB
class ChipReplies {
public:
    /// From now on the list says it is longer than one read can carry.
    // uses-cert: stamp GOLD A5B3-7B09-D4EB-D0EF
    void announceHugeList() noexcept { hugeList_ = true; }

    /// From now on the chip says a new service list is ready, once.
    // uses-cert: stamp GOLD 89E1-7C75-66EA-CB54
    void announceList() noexcept { listNews_ = true; }

    /// From now on no tune ever ends: STCINT stays low.
    // uses-cert: stamp GOLD A27C-EE34-BA8F-3D1D
    void withholdStc() noexcept { stc_ = 0; }

    /// The station of these chip units is strong and this many FREQOFF
    /// steps off.
    // uses-cert: stamp GOLD 4ED4-88D6-80E5-41A4
    void hearStation(std::uint16_t units, std::int8_t steps)
    {
        stations_[units] = steps;
    }

    /// From now on every command of this opcode answers these bytes.
    // uses-cert: stamp GOLD 862F-E0F9-127B-0C35
    void answerWith(std::uint8_t opcode,
                    std::span<const std::uint8_t> reply)
    {
        canned_[opcode].assign(reply.begin(), reply.end());
    }

    /// The programmed bands, when a test sets them.
    // uses-cert: stamp GOLD AB59-A75E-AA52-40D1
    [[nodiscard]] FakeAir& air() noexcept { return air_; }

    /// Notes which channel was tuned.
    // uses-cert: stamp GOLD 670E-B5D0-4DBA-76B9
    void tuned(std::uint16_t units)
    {
        const auto found = stations_.find(units);
        steps_.reset();
        if (found != stations_.end()) {
            steps_ = found->second;
        }
    }

    /// Adds to a reply what a tuner expects after this command.
    // uses-cert: stamp GOLD 2773-FAD7-CE44-385A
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
    // uses-cert: stamp GOLD E17B-EB82-7678-9851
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

    // uses-cert: stamp GOLD 485F-F199-942F-10C5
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

    // uses-cert: stamp GOLD 3ADF-9770-1F93-A66B
    static void copy(std::span<const std::uint8_t> reply,
                     std::span<std::uint8_t> in)
    {
        std::ranges::copy(reply.first(std::min(reply.size(), in.size())),
                          in.begin());
    }

    // uses-cert: stamp GOLD 7EF2-2AA2-22D0-52AA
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
// uses-cert: stamp GOLD 32FA-6A06-18E9-211F
class ServiceChip final : public platform::ISpiDevice {
public:
    /// The inner chip must outlive this one.
    // uses-cert: stamp GOLD 83EB-CDB7-9E14-6244
    explicit ServiceChip(BootChip& inner) noexcept : inner_(inner) {}

    /// Every transfer, reads and writes.
    // uses-cert: stamp GOLD 32C3-DC48-71EB-9318
    [[nodiscard]] std::size_t transfers() const noexcept { return count_; }

    /// The last FM or DAB tune command written.
    // uses-cert: stamp GOLD E6EF-4B6F-2A0F-AFA2
    [[nodiscard]] const std::vector<std::uint8_t>& tune() const noexcept
    {
        return tune_;
    }

    /// What the chip answers to the tuners.
    // uses-cert: stamp GOLD D666-4013-C2D1-A378
    [[nodiscard]] ChipReplies& replies() noexcept { return replies_; }

    /// From now on every transfer fails, or goes through again.
    // uses-cert: stamp GOLD 5664-63A7-196F-334B
    void breakBus() noexcept { broken_ = true; }
    /// Undoes breakBus.
    // uses-cert: stamp GOLD 0635-0469-3E99-6A44
    void repairBus() noexcept { broken_ = false; }

    /// Runs hook at every later transfer; an empty one stops.
    // uses-cert: stamp GOLD 1D00-93D8-C97F-3F38
    void duringTransfer(std::function<void()> hook)
    {
        hook_ = std::move(hook);
    }

    /// Forwards the transfer, then adds what a tuner expects.
    // uses-cert: stamp GOLD 98F3-82EC-468F-B6FF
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
    // uses-cert: stamp GOLD 310E-8E64-69B1-D382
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
    // uses-cert: stamp GOLD E75C-2002-81A4-C074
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
// uses-cert: stamp GOLD BE21-9B2B-E45D-3888
class FakeAnalog final : public radio::IAnalogState {
public:
    /// What the test set; on at the start.
    // uses-cert: stamp GOLD 4E39-771D-0998-4DB8
    [[nodiscard]] bool analogOn() const override { return on; }

    /// The power-ons the test counted.
    // uses-cert: stamp GOLD A987-23F1-BBF2-8F27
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
