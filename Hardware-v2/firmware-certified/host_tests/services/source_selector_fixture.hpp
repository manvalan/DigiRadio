// uses-cert: stamp-file GOLD FE86-57F3-5E3D-1352
/// @file
/// A selector over the fake ports, shared by its test files.
#pragma once

#include <gtest/gtest.h>

#include "source_selector_fakes.hpp"
#include "svc/source_selector.hpp"

namespace svc_test {

/// The calls of the first change after a power-on.
const CallLog kPowerUpSwitch{Call::Mute,    Call::Wait,
                             Call::Volume,  Call::Route,
                             Call::Profile, Call::Unmute};

/// The calls of a change that goes through.
const CallLog kWholeSwitch{Call::Mute, Call::Wait, Call::Route,
                           Call::Profile, Call::Unmute};

/// The calls when the route is refused and the old one written back.
const CallLog kSwitchWithRewrite{Call::Mute, Call::Wait, Call::Route,
                                 Call::Route, Call::Unmute};

/// Fixture: a selector on FM over fake ports.
// uses-cert: stamp GOLD ACE5-E16F-879A-42BD
class SourceSelectorFixture : public ::testing::Test,
                              protected svc_test::FakeBoard {
protected:
    svc::SourceSelector selector_{ports(), AudioSource::Fm};

    /// Routes the initial source, then forgets the calls made.
    // uses-cert: stamp GOLD 1373-4D43-0023-0122
    void routeInitialSource()
    {
        svc_test::routeAndForget(*this, selector_);
    }
};

}  // namespace svc_test
