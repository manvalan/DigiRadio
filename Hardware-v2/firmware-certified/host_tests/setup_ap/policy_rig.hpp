// uses-cert: stamp-file GOLD C2BE-CD5F-4EFA-DDE8
/// @file
/// A policy driven with instants in milliseconds.
#pragma once

#include "ap_test_constants.hpp"
#include "instant_at.hpp"
#include "setup_ap/access_point_policy.hpp"

namespace setup_ap_test {

/// Credentials stored and no network.
constexpr setup_ap::NetworkObservation kLost{
    core::LinkState::Down, boot::CredentialPresence::Present,
    setup_ap::UpdateActivity::Idle};

/// Credentials stored and on the network.
constexpr setup_ap::NetworkObservation kJoined{
    core::LinkState::Up, boot::CredentialPresence::Present,
    setup_ap::UpdateActivity::Idle};

/// Nothing stored, so no network.
constexpr setup_ap::NetworkObservation kUnset{
    core::LinkState::Down, boot::CredentialPresence::Missing,
    setup_ap::UpdateActivity::Idle};

/// The policy of the product and the way to ask it.
// uses-cert: stamp GOLD BF17-6DE6-5089-E7B6
struct PolicyRig {
    /// The policy under test.
    setup_ap::AccessPointPolicy policy{setup_ap::kDefaultApTiming};

    /// What the policy asks at the instant.
    // uses-cert: stamp GOLD 9BC6-E4AB-3B43-D684
    setup_ap::ApCommand at(core::Delay<core::ms> since,
                           const setup_ap::NetworkObservation& seen,
                           setup_ap::ApState state)
    {
        return policy.decide(seen, state, test_time::at(since));
    }

    /// What the policy asks with the access point closed.
    // uses-cert: stamp GOLD 80A4-B424-DB98-AA41
    setup_ap::ApCommand closed(core::Delay<core::ms> since,
                               const setup_ap::NetworkObservation& seen)
    {
        return at(since, seen, setup_ap::ApState::Off);
    }
};

}  // namespace setup_ap_test
