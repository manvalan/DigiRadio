// uses-cert: stamp-file GOLD FECD-FDE5-9A11-D90D
/// @file
/// Host tests of the shutdown trace kept in memory in front of its store.

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "power/remembered_trace.hpp"
#include "power/ship_mode.hpp"
#include "power_core_test_constants.hpp"
#include "ship_fakes.hpp"

namespace {

using power::RememberedTrace;

/// The full trace of the core tests.
// uses-cert: stamp GOLD 60FD-2DC3-DBBF-C12E
power::ShutdownTrace storedTrace()
{
    return *power::decodeTrace(power_test::kFullTraceBlob);
}

/// A store that refuses every record.
// uses-cert: stamp GOLD 00CF-0E35-793D-961B
class RefusingTrace final : public power::IShutdownTrace {
public:
    // uses-cert: stamp GOLD 6D02-D7AE-452F-1B00
    [[nodiscard]] platform::PlatformStatus record(
        const power::ShutdownTrace&) override
    {
        return std::unexpected(platform::PlatformError::Driver);
    }

    // uses-cert: stamp GOLD AE16-213F-5073-8520
    [[nodiscard]] std::optional<power::ShutdownTrace> last() const override
    {
        return std::nullopt;
    }
};

// uses-cert: stamp GOLD 0538-901C-2FC7-AD1F
TEST(RememberedTrace, ReadsTheStoreOnlyWhenPrimed)
{
    std::vector<std::string> log;
    power_test::FakeShutdownTrace store{log};
    store.written.push_back(storedTrace());
    RememberedTrace trace{store};
    EXPECT_FALSE(trace.last().has_value());
    trace.prime();
    EXPECT_EQ(trace.last(), storedTrace());
}

// uses-cert: stamp GOLD B11B-7B06-D987-1BB7
TEST(RememberedTrace, AnEmptyStoreLeavesNothing)
{
    std::vector<std::string> log;
    power_test::FakeShutdownTrace store{log};
    RememberedTrace trace{store};
    trace.prime();
    EXPECT_FALSE(trace.last().has_value());
}

// uses-cert: stamp GOLD 615B-815A-D2F8-849C
TEST(RememberedTrace, RecordsInTheStoreAndRemembers)
{
    std::vector<std::string> log;
    power_test::FakeShutdownTrace store{log};
    RememberedTrace trace{store};
    ASSERT_TRUE(trace.record(storedTrace()).has_value());
    ASSERT_EQ(store.written.size(), 1U);
    EXPECT_EQ(store.written.front(), storedTrace());
    EXPECT_EQ(trace.last(), storedTrace());
}

// uses-cert: stamp GOLD A823-B30A-6D60-CAB9
TEST(RememberedTrace, ARefusedRecordIsNotRemembered)
{
    RefusingTrace store;
    RememberedTrace trace{store};
    EXPECT_FALSE(trace.record(storedTrace()).has_value());
    EXPECT_FALSE(trace.last().has_value());
}

}  // namespace
