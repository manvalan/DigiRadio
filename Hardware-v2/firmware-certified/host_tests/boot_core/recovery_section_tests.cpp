// uses-cert: stamp-file GOLD ABAC-B1B6-4E39-2C7B
/// @file
/// Host tests of the "recovery" section of the health card.

#include <array>
#include <optional>
#include <string>

#include <gtest/gtest.h>

#include "api/json_reader.hpp"
#include "boot/health_endpoint.hpp"
#include "boot/health_sections.hpp"
#include "boot/recovery_section.hpp"
#include "boot/safe_return_status.hpp"
#include "fakes.hpp"
#include "fakes_io.hpp"
#include "health_sections_test_constants.hpp"

/// The section has the fixed name of its member.
// uses-cert: stamp GOLD E088-67C9-95C6-A5C7
TEST(RecoverySectionTest, IsNamedRecovery)
{
    const boot::SafeReturnStatusCell cell;
    const boot::RecoverySection section{cell};
    EXPECT_EQ(section.name().text(), "recovery");
}

/// With no failed request the return to the safe image is ok.
// uses-cert: stamp GOLD CF4F-4EDE-5328-F9E1
TEST(RecoverySectionTest, ReportsOkWhenNothingFailed)
{
    const boot::SafeReturnStatusCell cell;
    const boot::RecoverySection section{cell};
    EXPECT_EQ(section.renderValue().value().text(),
              "{\"safe_return\":\"ok\"}");
}

/// A failure published after the composition is read at the next call.
// uses-cert: stamp GOLD 278D-C5D6-7BF3-3108
TEST(RecoverySectionTest, ReportsAFailedReturn)
{
    boot::SafeReturnStatusCell cell;
    const boot::RecoverySection section{cell};
    cell.set(boot::SafeReturnStatus::Failed);
    EXPECT_EQ(section.renderValue().value().text(),
              "{\"safe_return\":\"failed\"}");
}

/// The minimal mode is told apart from a failed return.
// uses-cert: stamp GOLD FBD1-DE7A-D4A6-90A3
TEST(RecoverySectionTest, ReportsTheMinimalMode)
{
    boot::SafeReturnStatusCell cell;
    const boot::RecoverySection section{cell};
    cell.set(boot::SafeReturnStatus::MinimalMode);
    EXPECT_EQ(section.renderValue().value().text(),
              "{\"safe_return\":\"minimal_mode\"}");
}

/// The whole answer of the health route carries the section, and the card
/// accepts its name.
// uses-cert: stamp GOLD 2BF8-3A43-C005-D297
TEST(RecoverySectionTest, HealthAnswerContainsTheSection)
{
    boot::SafeReturnStatusCell cell;
    cell.set(boot::SafeReturnStatus::Failed);
    const boot::RecoverySection section{cell};
    const std::array<const boot::IHealthSection*, 1> list{&section};
    const auto sections = boot::HealthSections::create(list);
    ASSERT_TRUE(sections.has_value());
    fakes::FakeHealthSource health;
    boot::HealthEndpoint endpoint{
        health, boot::BuildInfo{boot_test::kSectionsFirmware}, *sections};

    const auto response =
        endpoint.handle({boot::HttpMethod::Get, "/api/health", {}});

    EXPECT_NE(response.body.find(
                  ",\"recovery\":{\"safe_return\":\"failed\"}}"),
              std::string::npos)
        << response.body;
    EXPECT_TRUE(api::JsonReader::parse(response.body).has_value());
}
