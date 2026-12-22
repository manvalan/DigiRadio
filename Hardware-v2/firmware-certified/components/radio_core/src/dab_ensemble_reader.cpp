// uses-cert: stamp-file GOLD 0448-6B5A-002D-4908
/// @file
/// The ensemble.

#include "radio/dab_ensemble_reader.hpp"

#include <algorithm>
#include <array>
#include <string_view>

#include "radio/dab_command.hpp"
#include "radio/tuner_constants.hpp"
#include "reply_bytes.hpp"

namespace radio {

namespace {

/// The label without the padding at its end.
// uses-cert: stamp GOLD C1FA-6AB4-28FD-90F0
StationText labelOf(std::span<const std::uint8_t> payload) noexcept
{
    std::array<char, kEnsemblePayloadBytes - kEnsembleLabelAt> text{};
    std::ranges::copy(
        payload.subspan(kEnsembleLabelAt, text.size()), text.begin());
    std::string_view label(text.data(), text.size());
    const std::size_t last = label.find_last_not_of(std::string_view(" \0", 2));
    label = label.substr(0, last == std::string_view::npos ? 0 : last + 1);
    return StationText::fitted(label);
}

/// The identity a reply carries.
// uses-cert: stamp GOLD 466E-191F-96F9-AC23
RadioResult<DabEnsembleInfo> infoOf(const SiReply& reply) noexcept
{
    const auto payload = reply.payload();
    if (payload.size() < kEnsemblePayloadBytes) {
        return std::unexpected(RadioError::BadReply);
    }
    return DabEnsembleInfo{
        DabEnsembleId{readLe16(payload, kEnsembleIdAt)}, labelOf(payload)};
}

}  // namespace

// uses-cert: stamp GOLD 58ED-FF23-8B2D-4C63
DabEnsembleReader::DabEnsembleReader(const TunerLink& link) noexcept
    : link_(link)
{
}

// uses-cert: stamp GOLD E79A-3E2B-41EA-0C18
RadioResult<DabEnsembleInfo> DabEnsembleReader::read()
{
    std::array<std::uint8_t, kEnsembleReplyBytes> buffer{};
    return link_.query(dabGetEnsembleInfo(), buffer).and_then(infoOf);
}

}  // namespace radio
