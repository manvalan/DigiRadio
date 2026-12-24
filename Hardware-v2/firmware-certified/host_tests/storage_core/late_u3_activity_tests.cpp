// uses-cert: stamp-file GOLD DEA0-0DC7-D3B1-7D8B
/// @file
/// Host tests of what U3 is doing before and after it has an owner.

#include <gtest/gtest.h>

#include "storage/late_u3_activity.hpp"

namespace {

using storage::U3Activity;

/// An owner that is erasing U3.
// uses-cert: stamp GOLD CE7C-A7CE-1003-45E4
class ErasingOwner final : public storage::IU3Activity {
public:
    // uses-cert: stamp GOLD E094-B76D-4C04-32EA
    [[nodiscard]] U3Activity activity() const override
    {
        return U3Activity::Erasing;
    }
};

// uses-cert: stamp GOLD 77A6-BF4D-81BB-76F6
TEST(LateU3Activity, IsIdleWithoutAnOwner)
{
    const storage::LateU3Activity late;
    EXPECT_EQ(late.activity(), U3Activity::Idle);
}

// uses-cert: stamp GOLD 3169-CA1C-DB00-CA33
TEST(LateU3Activity, AsksTheOwnerOnceBound)
{
    const ErasingOwner owner;
    storage::LateU3Activity late;
    late.bind(owner);
    EXPECT_EQ(late.activity(), U3Activity::Erasing);
}

}  // namespace
