// uses-cert: stamp-file GOLD 27CB-CC7D-48A6-63DC
/// @file
/// Host tests of what U3 is doing before and after it has an owner.

#include <gtest/gtest.h>

#include "storage/late_u3_activity.hpp"

namespace {

using storage::U3Activity;

/// An owner that is erasing U3.
// uses-cert: stamp GOLD 7180-3182-F41E-7D4F
class ErasingOwner final : public storage::IU3Activity {
public:
    // uses-cert: stamp GOLD C61D-9E75-A362-4B08
    [[nodiscard]] U3Activity activity() const override
    {
        return U3Activity::Erasing;
    }
};

// uses-cert: stamp GOLD B9F7-9711-84CA-BDDA
TEST(LateU3Activity, IsIdleWithoutAnOwner)
{
    const storage::LateU3Activity late;
    EXPECT_EQ(late.activity(), U3Activity::Idle);
}

// uses-cert: stamp GOLD EFDF-CFDB-DB5E-6ED9
TEST(LateU3Activity, AsksTheOwnerOnceBound)
{
    const ErasingOwner owner;
    storage::LateU3Activity late;
    late.bind(owner);
    EXPECT_EQ(late.activity(), U3Activity::Erasing);
}

}  // namespace
