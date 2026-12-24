// uses-cert: stamp-file GOLD 83E0-BE69-0AE9-8DFD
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
// uses-cert: stamp GOLD BE9B-B940-2A6D-B062
class U3Probe {
public:
    /// The ID that an idle bus answered, known or not.
    // uses-cert: stamp GOLD 09BF-6D23-F4EF-2EB8
    [[nodiscard]] static U3Probe read(const JedecId& id) noexcept
    {
        return U3Probe{ProbeStatus::Read, id};
    }

    /// Nothing was read.
    // uses-cert: stamp GOLD 974E-EFA4-D63B-F5E1
    [[nodiscard]] static U3Probe failed() noexcept
    {
        return U3Probe{ProbeStatus::ReadFailed, std::nullopt};
    }

    /// The part answered the ID but did not finish its write in time.
    // uses-cert: stamp GOLD A0EA-311A-E6A0-C2F6
    [[nodiscard]] static U3Probe busy(const JedecId& id) noexcept
    {
        return U3Probe{ProbeStatus::Busy, id};
    }

    /// Which of the three happened.
    // uses-cert: stamp GOLD 892B-F797-DFD4-2949
    [[nodiscard]] ProbeStatus status() const noexcept { return status_; }

    /// The ID, or nothing when the read failed.
    // uses-cert: stamp GOLD AAC6-7A27-CC8C-CD49
    [[nodiscard]] std::optional<JedecId> id() const noexcept { return id_; }

private:
    // uses-cert: stamp GOLD CA8F-6E35-9BD3-B83B
    U3Probe(ProbeStatus status, std::optional<JedecId> id) noexcept
        : status_{status}, id_{id}
    {
    }

    ProbeStatus status_;
    std::optional<JedecId> id_;
};

}  // namespace storage
