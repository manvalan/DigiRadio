// uses-cert: stamp-file GOLD 0C3C-756E-9581-B51F
/// @file
/// The recovery image the release site offers now.
#pragma once

#include <optional>

#include "api/release_types.hpp"
#include "api/site_approval.hpp"
#include "api/site_fetch.hpp"
#include "recovery/recovery_entry.hpp"

namespace api {

/// Where the installer asks what to install.
// uses-cert: stamp GOLD D1C4-AB64-8897-8DBC
class IRecoveryOffer {
public:
    /// Lets the concrete source release its resources.
    virtual ~IRecoveryOffer() = default;

    /// The entry offered now, if one can be read. It may block on the
    /// network.
    [[nodiscard]] virtual std::optional<recovery::RecoveryEntry> read()
        const = 0;
};

/// Reads the manifest where SiteApproval reads it, and gives the recovery
/// entry only of a manifest of this board and project.
// uses-cert: stamp GOLD 4A1B-999C-77A6-2EC6
class SiteRecovery final : public IRecoveryOffer {
public:
    /// Reads through the port, which must outlive it.
    SiteRecovery(const ISiteFetch& site, ExpectedRelease expected);

    /// One read of the manifest.
    [[nodiscard]] std::optional<recovery::RecoveryEntry> read()
        const override;

private:
    const ISiteFetch& site_;
    SiteUrl manifest_;
    ExpectedRelease expected_;
};

}  // namespace api
