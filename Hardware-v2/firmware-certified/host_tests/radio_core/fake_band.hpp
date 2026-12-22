// uses-cert: stamp-file GOLD 53C2-B3D8-E20A-F123
/// @file
/// A band programmed with stations: it answers tunes, seeks and their
/// cancellation as the chip does.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <span>
#include <vector>

#include "scan_test_constants.hpp"

namespace radio_test {

/// Signal of a programmed station.
// uses-cert: stamp GOLD DAB6-1C3D-DB2C-A36D
struct BandStation {
    /// Strength, in dBuV.
    std::uint8_t rssi = kBandStrongRssi;
    /// Signal to noise ratio, in dB.
    std::uint8_t snr = kBandStrongSnr;
};

/// The stations of a fake FM band, in chip units of 10 kHz.
// uses-cert: stamp GOLD 2A24-E120-EB05-5DA5
class FakeBand {
public:
    /// Puts a station on the air.
    // uses-cert: stamp GOLD B415-E745-B31E-4FFA
    void air(std::uint16_t units, const BandStation& station = BandStation())
    {
        stations_[units] = station;
    }

    /// The seek from now on needs this many looks to end.
    // uses-cert: stamp GOLD 33D6-0EEB-9E98-7483
    void slowDown(std::size_t looks) noexcept { slow_ = looks; }

    /// The values written to AUDIO_MUTE, oldest first.
    // uses-cert: stamp GOLD E86D-6212-691F-16EA
    [[nodiscard]] const std::vector<std::uint8_t>& mutes() const noexcept
    {
        return mutes_;
    }

    /// Takes the command the chip was written.
    // uses-cert: stamp GOLD F6A9-17AB-8C0D-AD63
    void note(std::span<const std::uint8_t> out)
    {
        if (isMute(out)) {
            mutes_.push_back(out[kBandValueAt]);
        }
        if (out.front() == kBandTuneOp) {
            tuned_ = static_cast<std::uint16_t>(
                out[kBandTuneLowAt] |
                (out[kBandTuneHighAt] << kBandByteBits));
            limit_ = false;
        }
        if (out.front() == kBandSeekOp) {
            seek(out[kBandSeekFlagsAt]);
        }
        if (out.front() == kBandRsqOp && out[1] == kBandCancelArg) {
            pending_ = 0;
        }
    }

    /// The channel the chip is on.
    // uses-cert: stamp GOLD A48A-FA15-3F45-F43A
    [[nodiscard]] std::uint16_t tuned() const noexcept { return tuned_; }

    /// The STC bit of the status of this look.
    // uses-cert: stamp GOLD 7842-3D32-E5B8-2287
    [[nodiscard]] bool reachedStc() const noexcept { return pending_ == 0; }

    /// Writes the FM_RSQ_STATUS reply, then counts the look down.
    // uses-cert: stamp GOLD 62D3-6D1B-DED9-0655
    void answer(std::span<std::uint8_t> in)
    {
        if (in.size() >= kBandReplyBytes) {
            std::ranges::fill(in, std::uint8_t{0});
            in[1] = reachedStc() ? kBandCtsStc : kBandCts;
            describe(in);
        }
        if (pending_ != 0) {
            --pending_;
        }
    }

private:
    /// Whether the command sets AUDIO_MUTE.
    // uses-cert: stamp GOLD CEF2-3FB3-60FE-370F
    [[nodiscard]] static bool isMute(std::span<const std::uint8_t> out)
    {
        return out.front() == kBandSetPropertyOp &&
               out[kBandPropertyLowAt] == kBandMuteLow &&
               out[kBandPropertyHighAt] == kBandMuteHigh;
    }

    /// The fields after the status.
    // uses-cert: stamp GOLD 6194-B1B9-FB9B-4EF8
    void describe(std::span<std::uint8_t> in) const
    {
        const auto found = stations_.find(tuned_);
        const bool heard = found != stations_.end() && reachedStc();
        in[kBandFlagsAt] = static_cast<std::uint8_t>(
            (heard ? kBandValidBit : 0) | (limit_ ? kBandLimitFlag : 0));
        in[kBandFreqLowAt] = static_cast<std::uint8_t>(tuned_);
        in[kBandFreqHighAt] =
            static_cast<std::uint8_t>(tuned_ >> kBandByteBits);
        if (heard) {
            in[kBandRssiAt] = found->second.rssi;
            in[kBandSnrAt] = found->second.snr;
        }
    }

    /// Moves to the next station in the way of the flags.
    // uses-cert: stamp GOLD FE70-8B91-EC91-927F
    void seek(std::uint8_t flags)
    {
        pending_ = slow_;
        limit_ = false;
        if ((flags & kBandUpFlag) != 0) {
            climb(flags);
        } else {
            descend(flags);
        }
    }

    /// The next station above, or the end of the band.
    // uses-cert: stamp GOLD E3B6-E1E4-7694-02BC
    void climb(std::uint8_t flags)
    {
        const auto next = stations_.upper_bound(tuned_);
        if (next != stations_.end()) {
            tuned_ = next->first;
            return;
        }
        limit_ = true;
        const bool round = (flags & kBandWrapFlag) != 0;
        tuned_ = round && !stations_.empty() ? stations_.begin()->first
                                             : kBandTopUnits;
    }

    /// The next station below, or the end of the band.
    // uses-cert: stamp GOLD 2B9F-0741-3D51-FC44
    void descend(std::uint8_t flags)
    {
        auto next = stations_.lower_bound(tuned_);
        if (next != stations_.begin()) {
            tuned_ = (--next)->first;
            return;
        }
        limit_ = true;
        const bool round = (flags & kBandWrapFlag) != 0;
        tuned_ = round && !stations_.empty() ? stations_.rbegin()->first
                                             : kBandBottomUnits;
    }

    std::map<std::uint16_t, BandStation> stations_;
    std::uint16_t tuned_ = kBandBottomUnits;
    std::size_t pending_ = 0;
    std::size_t slow_ = 0;
    bool limit_ = false;
    std::vector<std::uint8_t> mutes_;
};

}  // namespace radio_test
