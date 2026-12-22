// uses-cert: stamp-file GOLD 8F78-36B9-97C7-4748
/// @file
/// Ensembles on the air: it answers the DAB commands of a sweep.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <map>
#include <span>
#include <vector>

#include "scan_test_constants.hpp"

namespace radio_test {

/// One ensemble of a channel.
// uses-cert: stamp GOLD D171-6A55-3010-7AA9
struct BandEnsemble {
    /// FIC quality of its signal.
    std::uint8_t fic = kGoodFic;
    /// Services of its list.
    std::size_t services = kFewServices;
    /// Events asked before the list is ready.
    std::size_t looks = 0;
};

/// The ensembles of a fake Band III, by channel index.
// uses-cert: stamp GOLD 91CF-6D5F-C02D-495B
class FakeDabBand {
public:
    /// Puts an ensemble on a channel.
    // uses-cert: stamp GOLD F8A2-721E-7E8B-231A
    void air(std::uint8_t channel, const BandEnsemble& ensemble)
    {
        ensembles_[channel] = ensemble;
    }

    /// Takes the command the chip was written.
    // uses-cert: stamp GOLD AE07-AF18-2A9A-FA3B
    void note(std::span<const std::uint8_t> out)
    {
        if (out.front() == kBandDabTuneOp) {
            channel_ = out[kBandDabChannelAt];
            looks_ = 0;
        }
        if (out.front() == kBandEventsOp) {
            ++looks_;
        }
    }

    /// Writes the reply of this query; whether it is a DAB query.
    // uses-cert: stamp GOLD D6D5-07BE-70BD-5AAA
    bool answer(std::uint8_t last, std::span<std::uint8_t> in)
    {
        const auto payload = payloadOf(last);
        if (payload.empty() || in.size() < kBandHeadBytes) {
            return false;
        }
        std::ranges::fill(in, std::uint8_t{0});
        in[1] = kBandCtsStc;
        const auto count =
            std::min(payload.size(), in.size() - kBandHeadBytes);
        std::ranges::copy_n(payload.begin(), count,
                            in.begin() + kBandHeadBytes);
        return true;
    }

private:
    /// The payload of a query; empty for any other command.
    // uses-cert: stamp GOLD B385-1679-03E4-CC14
    [[nodiscard]] std::vector<std::uint8_t> payloadOf(std::uint8_t last) const
    {
        if (last == kBandDigradOp) {
            return digrad();
        }
        if (last == kBandEventsOp) {
            return {static_cast<std::uint8_t>(isReady() ? 1 : 0)};
        }
        if (last == kBandListOp) {
            return list();
        }
        if (last == kBandEnsembleOp) {
            return {kBandEnsembleId.begin(), kBandEnsembleId.end()};
        }
        return {};
    }

    /// The signal of the channel.
    // uses-cert: stamp GOLD 83A7-AB79-98D4-BBDE
    [[nodiscard]] std::vector<std::uint8_t> digrad() const
    {
        std::vector<std::uint8_t> reply(kBandDigradBytes, 0);
        const auto found = ensembles_.find(channel_);
        if (found != ensembles_.end()) {
            reply[kBandDigradFlagsAt] = kBandAcquired;
            reply[kBandDigradRssiAt] = kBandStrongRssi;
            reply[kBandDigradFicAt] = found->second.fic;
        }
        reply[kBandDigradIndexAt] = channel_;
        return reply;
    }

    /// Whether the list of the channel is complete.
    // uses-cert: stamp GOLD 1359-F3E0-AC34-570F
    [[nodiscard]] bool isReady() const
    {
        const auto found = ensembles_.find(channel_);
        return found != ensembles_.end() && looks_ > found->second.looks;
    }

    /// The service list of the channel.
    // uses-cert: stamp GOLD 9B83-0333-F456-8973
    [[nodiscard]] std::vector<std::uint8_t> list() const
    {
        const std::size_t count = ensembles_.at(channel_).services;
        const std::size_t size = kBandListHead + count * kBandServiceBytes;
        std::vector<std::uint8_t> reply(size, 0);
        reply[0] = static_cast<std::uint8_t>(size);
        reply[1] = static_cast<std::uint8_t>(size >> kBandByteBits);
        reply[kBandListCountAt] = static_cast<std::uint8_t>(count);
        for (std::size_t each = 0; each < count; ++each) {
            write(reply, each);
        }
        return reply;
    }

    /// Writes one service with one component and a lettered label.
    // uses-cert: stamp GOLD ACC0-14D6-DA6C-4799
    void write(std::vector<std::uint8_t>& reply, std::size_t each) const
    {
        const std::size_t at = kBandListHead + each * kBandServiceBytes;
        reply[at] = static_cast<std::uint8_t>(each + 1);
        reply[at + 1] = channel_;
        reply[at + kBandServiceCountAt] = 1;
        std::ranges::fill_n(reply.begin() + at + kBandServiceLabelAt,
                            kBandLabelBytes,
                            static_cast<std::uint8_t>('A' + channel_));
        reply[at + kBandServiceFixed] = 1;
    }

    std::map<std::uint8_t, BandEnsemble> ensembles_;
    std::uint8_t channel_ = 0;
    std::size_t looks_ = 0;
};

}  // namespace radio_test
