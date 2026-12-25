// uses-cert: stamp-file GOLD B3BE-60A3-EA70-135C
/// @file
/// Tests of the sink of the user's saves.
#include <gtest/gtest.h>

#include "boot/marking_credential_sink.hpp"
#include "mirror_fakes.hpp"

namespace {

/// A production writer a test can break.
// uses-cert: stamp GOLD 3AD2-D73E-7207-F72C
class WriterFake final : public boot::IWifiCredentialSink {
public:
    bool broken = false;
    int saves = 0;

    // uses-cert: stamp GOLD 40BD-4E57-B5F3-1BBE
    [[nodiscard]] std::expected<void, boot::CredError> save(
        const boot::WifiCredentials&) override
    {
        ++saves;
        if (broken) {
            return std::unexpected(boot::CredError::StoreUnavailable);
        }
        return {};
    }
};

// uses-cert: stamp GOLD 42AA-DCA9-224A-DA94
class MarkingSinkTest : public ::testing::Test {
protected:
    WriterFake writer_;
    boot_test::MarkFake newer_;
    boot::MarkingCredentialSink sink_{writer_, newer_};
    boot::WifiCredentials home_ =
        *boot::WifiCredentials::create("home", "wordtest-a");
};

}  // namespace

// uses-cert: stamp GOLD 504F-8088-AC0E-E42E
TEST_F(MarkingSinkTest, ASaveThatWorksSetsTheMark)
{
    ASSERT_TRUE(sink_.save(home_).has_value());

    EXPECT_EQ(writer_.saves, 1);
    EXPECT_EQ(newer_.held, boot::ProductionNewer::Yes);
}

// uses-cert: stamp GOLD 5870-7550-A32F-C704
TEST_F(MarkingSinkTest, AFailedSaveSetsNoMark)
{
    writer_.broken = true;

    EXPECT_FALSE(sink_.save(home_).has_value());

    EXPECT_EQ(newer_.held, boot::ProductionNewer::No);
}

// uses-cert: stamp GOLD 4AE4-1411-7B9B-750E
TEST_F(MarkingSinkTest, AMarkThatCannotBeWrittenKeepsTheSave)
{
    newer_.broken = true;

    EXPECT_TRUE(sink_.save(home_).has_value());

    EXPECT_EQ(writer_.saves, 1);
}
