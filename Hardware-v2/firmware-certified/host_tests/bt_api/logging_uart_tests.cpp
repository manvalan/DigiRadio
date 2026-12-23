// uses-cert: stamp-file GOLD 6526-DDFD-45CB-6568
/// @file
/// Tests of the UART that records the lines of the module.
#include <gtest/gtest.h>

#include <array>
#include <string>
#include <vector>

#include "bt1058/bt_session_constants.hpp"
#include "bt_api/logging_uart.hpp"
#include "bt_service_rig.hpp"

namespace {

using bt_api::BtLineDirection;

/// Keeps what was recorded.
// uses-cert: stamp GOLD CBAF-A6D0-2097-AC72
class KeptLog final : public bt_api::IBtLineLog {
public:
    // uses-cert: stamp GOLD F83D-6A8B-BDD2-F5E1
    void record(BtLineDirection direction, std::string_view line) override
    {
        (direction == BtLineDirection::Sent ? sent : received)
            .emplace_back(line);
    }

    std::vector<std::string> sent;
    std::vector<std::string> received;
};

// uses-cert: stamp GOLD 25D3-001C-8B49-53C2
class LoggingUartTest : public ::testing::Test {
protected:
    bt1058_test::UartLog wire_;
    bt1058_test::FakeUart inner_{wire_};
    KeptLog log_;
    bt_api::LoggingUart uart_{inner_, log_};

    // uses-cert: stamp GOLD 412F-6253-6435-5A9C
    void SetUp() override
    {
        wire_.lines.state = bt1058_test::Lines::Connected;
    }

    // uses-cert: stamp GOLD C460-52C3-C301-8096
    std::string readAll()
    {
        std::array<std::uint8_t, bt1058::kBtReadChunkBytes> buffer{};
        const auto size = uart_.read(
            buffer,
            platform::RxTimeout::fixed(core::Delay<core::ms>{0}));
        if (!size) {
            return {};
        }
        return std::string(buffer.begin(), buffer.begin() + size->value());
    }
};

// uses-cert: stamp GOLD CF11-2A47-507F-F01D
TEST_F(LoggingUartTest, WhatIsWrittenPassesUnchangedAndIsRecorded)
{
    const std::string line = "AT+SCAN=1\r\n";
    const std::vector<std::uint8_t> bytes(line.begin(), line.end());
    ASSERT_TRUE(uart_.write(bytes).has_value());
    EXPECT_EQ(wire_.written, std::vector<std::string>{line});
    EXPECT_EQ(log_.sent, std::vector<std::string>{"AT+SCAN=1"});
}

// uses-cert: stamp GOLD D4EE-7E2C-1D36-7ED9
TEST_F(LoggingUartTest, AFailedWriteRecordsNothing)
{
    wire_.writes = bt1058_test::Writes::Fail;
    const std::vector<std::uint8_t> bytes{'A', 'T', '\r', '\n'};
    EXPECT_FALSE(uart_.write(bytes).has_value());
    EXPECT_TRUE(log_.sent.empty());
}

// uses-cert: stamp GOLD 61BF-9CFE-C578-D1B5
TEST_F(LoggingUartTest, ReadLinesAreRecordedWholeAcrossReads)
{
    wire_.incoming = "+DEVSTAT=15\r\n+SCA";
    EXPECT_EQ(readAll(), "+DEVSTAT=15\r\n+SCA");
    wire_.incoming = "N=E\r\n";
    EXPECT_EQ(readAll(), "N=E\r\n");
    EXPECT_EQ(log_.received,
              (std::vector<std::string>{"+DEVSTAT=15", "+SCAN=E"}));
    EXPECT_EQ(readAll(), "");
}

}  // namespace
