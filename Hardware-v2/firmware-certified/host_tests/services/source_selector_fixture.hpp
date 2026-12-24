// uses-cert: stamp-file GOLD CF46-4096-7FDB-A46B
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
// uses-cert: stamp GOLD 4BF1-56B3-1744-61D7
class SourceSelectorFixture : public ::testing::Test,
                              protected svc_test::FakeBoard {
protected:
    svc::SourceSelector selector_{ports(), AudioSource::Fm};

    /// Routes the initial source, then forgets the calls made.
    // uses-cert: stamp GOLD D789-F1BD-A96D-8F95
    void routeInitialSource()
    {
        ASSERT_TRUE(selector_.sync().has_value());
        log_.clear();
        route_.routed.clear();
        wait_.waited.clear();
    }
};

}  // namespace svc_test
