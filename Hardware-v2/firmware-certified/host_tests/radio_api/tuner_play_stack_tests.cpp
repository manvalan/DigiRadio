// uses-cert: stamp-file GOLD CE11-71A7-CC76-64D4
/// @file
/// The stack the tuner adapter needs to play a DAB service whose list it
/// must load first. The play runs on the services task too (the DAB resume,
/// 8 KB), so asking whether a list is published must not copy one. The
/// play runs on a painted thread stack and must stay under a ceiling set
/// just above what it measures today, so that a ServiceList copied by
/// value again is enough to fail. Why the size is what it is:
/// stack_test_constants.hpp.

#include <cstddef>
#include <functional>
#include <memory>
#include <variant>

#include <gtest/gtest.h>

#include "../radio_shell/painted_stack.hpp"
#include "radio_api_test_constants.hpp"
#include "tuner_adapter_rig.hpp"

namespace {

using radio_shell_test::PaintedStack;

/// Plays the sample service on the painted stack: no list is published, so
/// the adapter loads one first. Whether the play ran there and succeeded.
// uses-cert: stamp GOLD 5607-8C09-9C8A-23EA
bool playOn(PaintedStack& stack, radio_api_test::Rig& rig)
{
    bool played = false;
    std::function<void()> play = [&rig, &played] {
        played = rig.adapter
                     .play({radio_api_test::kServiceId,
                            radio_api_test::kComponentId})
                     .has_value();
    };
    return stack.host(play) && played;
}

// uses-cert: stamp GOLD FD48-EEEC-7557-1CDE
TEST(TunerPlayStack, loadingTheListToPlayStaysUnderItsCeiling)
{
    if (radio_shell_test::kSanitizedFrames) {
        GTEST_SKIP() << "the stack budget is for the plain host build";
    }
    const auto rig = std::make_unique<radio_api_test::Rig>();
    PaintedStack stack{radio_shell_test::kHostRadioStack};
    ASSERT_TRUE(playOn(stack, *rig));
    ASSERT_FALSE(rig->queue.commands.empty());
    EXPECT_TRUE(std::holds_alternative<radio::command::LoadServices>(
        rig->queue.commands.front()));
    EXPECT_LE(stack.used(), radio_shell_test::kAdapterPlayStackCeiling)
        << "bytes of the stack used by the play";
}

}  // namespace
