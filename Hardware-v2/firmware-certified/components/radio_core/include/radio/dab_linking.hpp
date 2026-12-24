// uses-cert: stamp-file GOLD 17ED-8841-D3C7-8551
/// @file
/// Where the service on air is also sent: FIG 0/6, 0/24 and 0/21 as the
/// Si4684 gives them.
#pragma once

#include <cstdint>
#include <variant>

#include "core/id.hpp"
#include "radio/dab_channel.hpp"
#include "radio/dab_command.hpp"
#include "radio/dab_ids.hpp"
#include "radio/fixed_list.hpp"
#include "radio/fm_frequency.hpp"
#include "radio/linking_constants.hpp"
#include "radio/radio_error.hpp"
#include "radio/si_command.hpp"
#include "radio/si_reply.hpp"

namespace radio {

/// Tag of a linkage set number.
// uses-cert: stamp GOLD 536C-3B32-8F28-EB30
struct LinkageSetTag {
    using Rep = std::uint16_t;
};

/// Tag of an identifier inside a linkage set: a SId or a PI.
// uses-cert: stamp GOLD 8B6F-73F2-275F-8260
struct LinkIdTag {
    using Rep = std::uint32_t;
};

/// Tag of the key of a frequency entry: an EId or a PI.
// uses-cert: stamp GOLD 4E2B-7D75-EFA3-DAC6
struct FiKeyTag {
    using Rep = std::uint32_t;
};

using LinkageSetNumber = core::Id<LinkageSetTag>;
using LinkId = core::Id<LinkIdTag>;
using FiKey = core::Id<FiKeyTag>;

/// Whether the broadcaster has switched the link on.
enum class LinkActivation : std::uint8_t { Inactive, Active };

/// Same programme (hard) or related programme (soft).
enum class LinkHardness : std::uint8_t { Soft, Hard };

/// What the identifiers of a set are, as LINK_TYPE of AN649.
enum class LinkKind : std::uint8_t { Dab, RdsPi, AmFm, Drm };

/// One segment of a linkage set.
// uses-cert: stamp GOLD 0B59-8552-C75E-9C37
struct LinkageSet {
    LinkageSetNumber lsn{0};
    LinkActivation activation{LinkActivation::Inactive};
    LinkHardness hardness{LinkHardness::Soft};
    LinkKind kind{LinkKind::Dab};
    FixedList<LinkId, kMaxLinkIds> ids{};
};

using LinkageSets = FixedList<LinkageSet, kMaxLinkageSets>;

/// The other ensembles that carry the service.
using OtherEnsembles = FixedList<DabEnsembleId, kMaxOtherEnsembles>;

/// Where a frequency entry leads.
using FiTarget = std::variant<DabChannel, FmFrequency>;

/// One frequency of a DAB ensemble or of an FM station.
// uses-cert: stamp GOLD 25F7-9ADC-AC6D-C8B2
struct FrequencyEntry {
    FiKey key;
    FiTarget target;
};

using FrequencyEntries = FixedList<FrequencyEntry, kMaxFrequencyEntries>;

/// DAB_GET_SERVICE_LINKING_INFO of a service, with no filter.
[[nodiscard]] SiCommand dabGetServiceLinking(DabServiceId service) noexcept;

/// DAB_GET_OE_SERVICES_INFO of a service.
[[nodiscard]] SiCommand dabGetOeServices(DabServiceId service) noexcept;

/// DAB_GET_FREQ_INFO.
[[nodiscard]] SiCommand dabGetFreqInfo() noexcept;

/// Reads a 0xB7 reply; BadReply when a segment is cut.
[[nodiscard]] RadioResult<LinkageSets> parseServiceLinking(
    const SiReply& reply) noexcept;

/// Reads a 0xC1 reply; BadReply when the list is cut.
[[nodiscard]] RadioResult<OtherEnsembles> parseOeServices(
    const SiReply& reply) noexcept;

/// Reads a 0xBF reply, keeping DAB entries with a known index and FM
/// entries inside the band. BadReply when an entry is cut.
[[nodiscard]] RadioResult<FrequencyEntries> parseFreqInfo(
    const SiReply& reply) noexcept;

}  // namespace radio
