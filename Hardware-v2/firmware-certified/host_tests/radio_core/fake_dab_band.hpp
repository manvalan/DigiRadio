// uses-cert: stamp-file GOLD DF43-9AB2-FE70-3A3A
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
// uses-cert: stamp GOLD F70A-CB06-BCE3-BDD4
struct BandEnsemble {
    /// FIC quality of its signal.
    std::uint8_t fic = kGoodFic;
    /// Services of its list.
    std::size_t services = kFewServices;
    /// Events asked before the list is ready.
    std::size_t looks = 0;
    /// Services of the lists read before the one of `services`, one list
    /// at each look; empty when the first list is already the whole one.
    std::vector<std::size_t> growth{};
    /// The last services of each list carry data, not a programme.
    std::size_t data = 0;
    /// The last services of each list have no component.
    std::size_t bare = 0;
};

/// The ensembles of a fake Band III, by channel index.
// uses-cert: stamp GOLD 8FE6-C55E-3B09-CFA9
class FakeDabBand {
public:
    /// Puts an ensemble on a channel.
    // uses-cert: stamp GOLD 7C38-CBA1-7776-EA00
    void air(std::uint8_t channel, const BandEnsemble& ensemble)
    {
        ensembles_[channel] = ensemble;
    }

    /// Takes the command the chip was written.
    // uses-cert: stamp GOLD E480-4CC6-EFDE-FC4F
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
    // uses-cert: stamp GOLD 1581-1412-8DAF-DDD4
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
    // uses-cert: stamp GOLD 799C-BD23-4B73-8E42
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
    // uses-cert: stamp GOLD B699-46B1-EC3D-0639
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
    // uses-cert: stamp GOLD 81B7-AE70-A5D2-C1DF
    [[nodiscard]] bool isReady() const
    {
        const auto found = ensembles_.find(channel_);
        return found != ensembles_.end() && looks_ > found->second.looks;
    }

    /// The service list of the channel.
    // uses-cert: stamp GOLD 107B-2563-DDC4-1DED
    [[nodiscard]] std::vector<std::uint8_t> list() const
    {
        const std::size_t count = countNow();
        std::vector<std::uint8_t> reply(kBandListHead, 0);
        reply[kBandListCountAt] = static_cast<std::uint8_t>(count);
        for (std::size_t each = 0; each < count; ++each) {
            write(reply, each);
        }
        reply[0] = static_cast<std::uint8_t>(reply.size());
        reply[1] = static_cast<std::uint8_t>(reply.size() >> kBandByteBits);
        return reply;
    }

    /// Services of the list read at this look.
    // uses-cert: stamp GOLD 4EF2-E8DD-673C-50BB
    [[nodiscard]] std::size_t countNow() const
    {
        const BandEnsemble& ensemble = ensembles_.at(channel_);
        const std::size_t read = looks_ - ensemble.looks - 1;
        return read < ensemble.growth.size() ? ensemble.growth[read]
                                             : ensemble.services;
    }

    /// The flag of a service: data for the last ones of a list of count.
    // uses-cert: stamp GOLD 007E-E2E1-5EAF-E832
    [[nodiscard]] std::uint8_t flagOf(std::size_t each,
                                      std::size_t count) const
    {
        const std::size_t data = ensembles_.at(channel_).data;
        return each + data >= count ? kBandDataService : kBandAudioService;
    }

    /// Components of a service: none for the last ones of a list of count.
    // uses-cert: stamp GOLD 0BBE-FC9A-B6FC-C7C8
    [[nodiscard]] std::size_t componentsOf(std::size_t each,
                                           std::size_t count) const
    {
        const std::size_t bare = ensembles_.at(channel_).bare;
        return each + bare >= count ? 0 : 1;
    }

    /// Appends one service with its components and a lettered label.
    // uses-cert: stamp GOLD F11E-66FD-08D0-CE1E
    void write(std::vector<std::uint8_t>& reply, std::size_t each) const
    {
        const std::size_t at = reply.size();
        const std::size_t count = reply[kBandListCountAt];
        const std::size_t components = componentsOf(each, count);
        const std::size_t bytes =
            kBandServiceFixed + components * kBandComponentBytes;
        reply.resize(at + bytes);
        reply[at] = static_cast<std::uint8_t>(each + 1);
        reply[at + 1] = channel_;
        reply[at + kBandServiceInfoAt] = flagOf(each, count);
        reply[at + kBandServiceCountAt] =
            static_cast<std::uint8_t>(components);
        std::ranges::fill_n(reply.begin() + at + kBandServiceLabelAt,
                            kBandLabelBytes,
                            static_cast<std::uint8_t>('A' + channel_));
        if (components > 0) {
            reply[at + kBandServiceFixed] = 1;
        }
    }

    std::map<std::uint8_t, BandEnsemble> ensembles_;
    std::uint8_t channel_ = 0;
    std::size_t looks_ = 0;
};

}  // namespace radio_test
