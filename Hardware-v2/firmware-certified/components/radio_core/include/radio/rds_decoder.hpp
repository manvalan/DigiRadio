// uses-cert: stamp-file GOLD 11B7-F290-0682-B994
/// @file
/// Gives each RDS group to the decoders.
#pragma once

#include "core/point.hpp"
#include "radio/af_collector.hpp"
#include "radio/ct_tracker.hpp"
#include "radio/ps_assembler.hpp"
#include "radio/rds_group.hpp"
#include "radio/rds_identity.hpp"
#include "radio/rds_snapshot.hpp"
#include "radio/rt_assembler.hpp"
#include "radio/rt_plus_reader.hpp"

namespace radio {

/// What has been decoded of one station. Pure logic.
// uses-cert: stamp GOLD 2F14-91AB-8CAC-34C3
class RdsDecoder {
public:
    /// Takes one group read at this instant; a group whose block B is lost
    /// is dropped, its type unknown.
    void apply(const RdsGroup& group, core::Instant<core::ms> at) noexcept;

    /// The picture so far; sync is left Lost.
    [[nodiscard]] RdsSnapshot snapshot() const noexcept;

    /// Forgets the station.
    void reset() noexcept;

private:
    /// Name, text, tags and frequencies.
    void applyTexts(const RdsGroup& group) noexcept;

    RdsIdentity identity_;
    PsAssembler ps_;
    RtAssembler rt_;
    RtPlusReader plus_;
    AfCollector af_;
    CtTracker ct_;
};

}  // namespace radio
