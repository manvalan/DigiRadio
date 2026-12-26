// uses-cert: stamp-file GOLD A081-6DB3-D424-0BF0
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
// uses-cert: stamp GOLD 53B3-B9D0-72CA-7261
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
// uses-cert: stamp GOLD FA9F-E126-F2A1-B5DB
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
