// uses-cert: stamp-file GOLD A99F-D483-A962-D02E
/// @file
/// What one look at U3 found, with the failures kept apart from the answers,
/// so that a missing read never looks like an absent part.
#pragma once

#include <cstdint>
#include <optional>

#include "storage/jedec_id.hpp"

namespace storage {

/// Outcome of the probe of U3.
enum class ProbeStatus : std::uint8_t {
    /// The ID was read and the part is idle.
    Read,
    /// An exchange on the bus failed.
    ReadFailed,
    /// The part answered but stayed busy.
    Busy,
};

/// Result of the probe of U3. It holds an ID for Read and Busy only.
// uses-cert: stamp GOLD 7DED-C82E-AAE8-A05C
class U3Probe {
public:
    /// The ID that an idle bus answered, known or not.
    // uses-cert: stamp GOLD F4CB-D2F4-11A1-A5FE
    [[nodiscard]] static U3Probe read(const JedecId& id) noexcept
    {
        return U3Probe{ProbeStatus::Read, id};
    }

    /// Nothing was read.
    // uses-cert: stamp GOLD 6436-1099-A9BC-0822
    [[nodiscard]] static U3Probe failed() noexcept
    {
        return U3Probe{ProbeStatus::ReadFailed, std::nullopt};
    }

    /// The part answered the ID but did not finish its write in time.
    // uses-cert: stamp GOLD 0DC0-DCA4-5E68-2F64
    [[nodiscard]] static U3Probe busy(const JedecId& id) noexcept
    {
        return U3Probe{ProbeStatus::Busy, id};
    }

    /// Which of the three happened.
    // uses-cert: stamp GOLD DE95-959A-CE60-83F7
    [[nodiscard]] ProbeStatus status() const noexcept { return status_; }

    /// The ID, or nothing when the read failed.
    // uses-cert: stamp GOLD 712B-B979-9AB7-C3D3
    [[nodiscard]] std::optional<JedecId> id() const noexcept { return id_; }

private:
    // uses-cert: stamp GOLD 3350-AF19-23DD-55C2
    U3Probe(ProbeStatus status, std::optional<JedecId> id) noexcept
        : status_{status}, id_{id}
    {
    }

    ProbeStatus status_;
    std::optional<JedecId> id_;
};

}  // namespace storage
