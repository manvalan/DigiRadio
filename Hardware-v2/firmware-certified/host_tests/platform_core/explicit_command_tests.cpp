// uses-cert: stamp-file GOLD 20C8-7605-1DDF-A1E6
/// @file
/// Host tests of the proof that a person asked for a command.

#include <type_traits>

#include <gtest/gtest.h>

#include "platform/explicit_command.hpp"

namespace {

using platform::CommandSource;
using platform::ExplicitCommand;

static_assert(!std::is_default_constructible_v<ExplicitCommand>);
static_assert(!std::is_convertible_v<CommandSource, ExplicitCommand>);

}  // namespace

// uses-cert: stamp GOLD 8B11-35BD-7EB3-C81F
TEST(ExplicitCommand, KeepsTheSourceItWasBuiltWith)
{
    const ExplicitCommand http{CommandSource::Http};
    const ExplicitCommand ble{CommandSource::Ble};
    EXPECT_EQ(http.source(), CommandSource::Http);
    EXPECT_EQ(ble.source(), CommandSource::Ble);
}
