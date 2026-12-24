// uses-cert: stamp-file GOLD 6B02-4F59-3E48-C74A
/// @file
/// Tests of the validation of a UART link.
#include <gtest/gtest.h>

#include "bus_test_constants.hpp"
#include "platform/uart_lines.hpp"

namespace {

using platform::UartLinkConfig;
using platform::UartLinkFields;

constexpr UartLinkFields kFields{
    platform::UartPort{1}, platform_test::kLinkTx, platform_test::kLinkRx,
    platform_test::kLinkBaud, platform_test::kLinkRxBuffer};

// uses-cert: stamp GOLD 13DB-6A7D-89AE-52FE
TEST(UartLinkConfigTest, KeepsTheFieldsOfAGoodLink)
{
    const auto config = UartLinkConfig::make(kFields);
    ASSERT_TRUE(config.has_value());
    EXPECT_EQ(config->fields().tx, platform_test::kLinkTx);
    EXPECT_EQ(config->fields().rx, platform_test::kLinkRx);
    EXPECT_EQ(config->fields().baud, platform_test::kLinkBaud);
    EXPECT_EQ(config->fields().rxBuffer, platform_test::kLinkRxBuffer);
}

// uses-cert: stamp GOLD E459-0837-2DC2-8626
TEST(UartLinkConfigTest, RefusesOneGpioForBothLines)
{
    UartLinkFields fields = kFields;
    fields.rx = fields.tx;
    const auto config = UartLinkConfig::make(fields);
    ASSERT_FALSE(config.has_value());
    EXPECT_EQ(config.error(), platform::PlatformError::BadArgument);
}

}  // namespace
