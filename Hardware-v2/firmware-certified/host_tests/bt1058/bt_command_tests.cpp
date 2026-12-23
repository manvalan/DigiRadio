// uses-cert: stamp-file GOLD 6E0F-9887-4A55-85DE
/// @file
/// Tests of bt-status and bt-pair: the answers, the cells, the service that
/// takes the request, and that no text of a client reaches the module.
#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <string>

#include "ble_maint/ble_command_router.hpp"
#include "boot/http_types.hpp"
#include "bt1058/bt_at_line.hpp"
#include "bt1058/bt_endpoints.hpp"
#include "bt1058/bt_pairing_constants.hpp"
#include "bt_service_rig.hpp"

namespace {

using boot::HttpMethod;
using boot::HttpStatus;
using bt1058::A2dpState;
using bt1058::BtAtCommand;
using bt1058::BtPairingState;
using bt1058_test::ModuleModel;
using bt1058_test::ServiceFixture;
using commands::CommandId;

constexpr char kPairOn[] = "AT+PAIR=1\r\n";
constexpr char kRequested[] = "{\"pairing\":\"requested\"}";
constexpr char kAnalogOffRefusal[] =
    "{\"error\":\"bt_not_ready\",\"status\":\"analog_off\"}";
constexpr char kHostileBody[] = "AT+A2DPDISC\r\nAT+NAME=x,0\r\n";

/// Every command the board may send without arguments.
constexpr auto kBoardCommands = std::to_array<BtAtCommand>({
    BtAtCommand::Ping,          BtAtCommand::Version,
    BtAtCommand::Address,       BtAtCommand::NameGet,
    BtAtCommand::ModeGet,       BtAtCommand::ModeSetSource,
    BtAtCommand::AuxGet,        BtAtCommand::AuxSetI2s,
    BtAtCommand::I2sGet,        BtAtCommand::I2sSetSlave48k,
    BtAtCommand::PairOn,        BtAtCommand::PairOff,
    BtAtCommand::A2dpStatus,    BtAtCommand::A2dpDisconnect,
    BtAtCommand::A2dpAudioOn,   BtAtCommand::A2dpAudioOff,
    BtAtCommand::Reboot,
});

// uses-cert: stamp GOLD 0C1D-1CE8-B655-0EE3
boot::HttpRequest requestOf(HttpMethod method, std::string body = std::string())
{
    return boot::HttpRequest{method, {}, std::move(body)};
}

// uses-cert: stamp GOLD A455-A2E5-74A8-50C5
bool isBoardLine(const std::string& line)
{
    return std::ranges::any_of(kBoardCommands, [&line](BtAtCommand command) {
        return line == bt1058::atLine(command);
    });
}

/// Every state of the module in which bt-pair is refused.
constexpr auto kNotReady = std::to_array<boot::BtStatus>({
    boot::BtStatus::NotStarted,
    boot::BtStatus::AnalogOff,
    boot::BtStatus::Resetting,
    boot::BtStatus::WaitingModule,
    boot::BtStatus::WaitingDsp,
    boot::BtStatus::Configuring,
    boot::BtStatus::NoAnswer,
    boot::BtStatus::SettingsNotPersisted,
    boot::BtStatus::SettingsRefused,
    boot::BtStatus::RoleUnsupported,
    boot::BtStatus::Stopped,
});

/// The service with the two endpoints over its cells.
// uses-cert: stamp GOLD 7B26-549E-897B-C3F7
class CommandFixture : public ServiceFixture {
protected:
    bt1058::BtStatusEndpoint status_{{board_.cell, board_.link}};
    bt1058::BtPairEndpoint pair_{{board_.pairRequest, board_.cell}};
    ModuleModel model_;

    // uses-cert: stamp GOLD FF7B-7401-64D3-61DA
    std::string statusBody()
    {
        return status_.handle(requestOf(HttpMethod::Get)).body;
    }

    // uses-cert: stamp GOLD 36AF-DBD7-09F9-223E
    void ready() { startWith(model_, bt1058_test::kSettleSteps); }

    // uses-cert: stamp GOLD C85F-7C80-44B4-77DF
    auto askPairing(std::string body = std::string())
    {
        return pair_.handle(requestOf(HttpMethod::Post, std::move(body)));
    }
};

// uses-cert: stamp GOLD BD0B-6A33-0CD5-61F0
TEST_F(CommandFixture, StatusBeforeTheServiceRuns)
{
    const auto answer = status_.handle(requestOf(HttpMethod::Get));
    EXPECT_EQ(answer.status, HttpStatus::Ok);
    EXPECT_EQ(answer.body, "{\"bt\":\"not_started\",\"a2dp\":\"unknown\","
                           "\"pairing\":false}");
}

// uses-cert: stamp GOLD B6F5-A22D-DB48-9483
TEST_F(CommandFixture, StatusShowsTheModuleTheA2dpStateAndTheWindow)
{
    board_.cell.set(boot::BtStatus::Ready);
    board_.link.set(A2dpState::Streaming, BtPairingState::Open);
    EXPECT_EQ(statusBody(), "{\"bt\":\"ready\",\"a2dp\":\"streaming\","
                            "\"pairing\":true}");
}

// uses-cert: stamp GOLD D505-4BDB-7AC4-CDC4
TEST_F(CommandFixture, EveryA2dpStateHasItsName)
{
    constexpr auto kNames = std::to_array<std::string_view>(
        {"unknown", "unsupported", "standby", "connecting", "connected",
         "streaming", "paused"});
    for (std::size_t index = 0; index < kNames.size(); ++index) {
        board_.link.set(static_cast<A2dpState>(index), BtPairingState::Closed);
        const std::string member =
            "\"a2dp\":\"" + std::string(kNames[index]) + "\"";
        EXPECT_NE(statusBody().find(member), std::string::npos) << member;
    }
}

// uses-cert: stamp GOLD 3E14-C00E-425A-62B1
TEST_F(CommandFixture, StatusIsAQueryAndOnlyAGet)
{
    const auto answer = status_.handle(requestOf(HttpMethod::Post));
    EXPECT_EQ(answer.status, HttpStatus::NotFound);
    ready();
    const std::size_t written = board_.log.written.size();
    static_cast<void>(statusBody());
    step();
    // Only the periodic check that the module is alive may go out.
    for (std::size_t line = written; line < board_.log.written.size();
         ++line) {
        EXPECT_EQ(board_.log.written[line], bt1058::atLine(BtAtCommand::Ping));
    }
}

// uses-cert: stamp GOLD F39D-3955-44C7-7CC4
TEST_F(CommandFixture, PairIsAcceptedOnPostOnly)
{
    const auto refused = pair_.handle(requestOf(HttpMethod::Get));
    EXPECT_EQ(refused.status, HttpStatus::NotFound);
    ready();
    step();
    EXPECT_EQ(count(kPairOn), 0);
    const auto taken = askPairing();
    EXPECT_EQ(taken.status, HttpStatus::Accepted);
    EXPECT_EQ(taken.body, kRequested);
}

// uses-cert: stamp GOLD A132-9E0E-EAD2-95C4
TEST_F(CommandFixture, TheServiceTakesTheRequestOnceAndWritesPairOn)
{
    ready();
    askPairing();
    converse(model_, bt1058_test::kSettleSteps);
    EXPECT_EQ(count(kPairOn), 1);
    EXPECT_EQ(board_.link.pairing(), BtPairingState::Open);
    EXPECT_NE(statusBody().find("\"pairing\":true"), std::string::npos);
}

// uses-cert: stamp GOLD 871A-DEF4-59F3-A82C
TEST_F(CommandFixture, TheWindowClosesByItselfAndIsPublishedClosed)
{
    ready();
    askPairing();
    converse(model_, 1);
    nowMs_ += bt1058::kBtPairWindowMs;
    step();
    EXPECT_EQ(board_.link.pairing(), BtPairingState::Closing);
    EXPECT_NE(statusBody().find("\"pairing\":true"), std::string::npos);
    answer(model_, board_.log.written.back());
    step();
    EXPECT_EQ(board_.link.pairing(), BtPairingState::Closed);
}

// uses-cert: stamp GOLD 2005-150D-95A7-8963
TEST_F(CommandFixture, AnUnpoweredModuleDropsTheRequest)
{
    board_.analog.state = bt1058::AnalogState::Off;
    board_.pairRequest.requestOpen();
    step();
    EXPECT_EQ(board_.link.pairing(), BtPairingState::Closed);
    board_.analog.state = bt1058::AnalogState::On;
    ready();
    EXPECT_EQ(count(kPairOn), 0);
}

// uses-cert: stamp GOLD 9FEB-B00A-6FB5-98DB
TEST_F(CommandFixture, PairWithTheAnalogSupplyOffIsAConflict)
{
    board_.analog.state = bt1058::AnalogState::Off;
    step();
    const auto refused = askPairing();
    EXPECT_EQ(refused.status, HttpStatus::Conflict);
    EXPECT_EQ(refused.body, kAnalogOffRefusal);
}

/// The service is ready: a request left in the cell would be written.
// uses-cert: stamp GOLD E180-6C67-8D96-5670
TEST_F(CommandFixture, PairNotReadyNamesTheStateAndLeavesNoRequest)
{
    ready();
    for (const boot::BtStatus state : kNotReady) {
        board_.cell.set(state);
        const auto refused = askPairing();
        const std::string body =
            "{\"error\":\"bt_not_ready\",\"status\":\"" +
            std::string(boot::btStatusName(state)) + "\"}";
        EXPECT_EQ(refused.status, HttpStatus::Conflict) << body;
        EXPECT_EQ(refused.body, body);
        converse(model_, bt1058_test::kSettleSteps);
        EXPECT_EQ(count(kPairOn), 0) << body;
    }
}

// uses-cert: stamp GOLD 572D-B5E5-5A72-B06A
TEST_F(CommandFixture, OverBlePairNotReadyGivesTheSameRefusal)
{
    ble_maint::BleCommandRouter router{ble_maint::BleEndpoints{
        status_, status_, status_, {&status_, &pair_}}};
    board_.analog.state = bt1058::AnalogState::Off;
    step();
    const auto refused = router.run(CommandId::BtPair, kHostileBody);
    EXPECT_EQ(refused.status, HttpStatus::Conflict);
    EXPECT_EQ(refused.body, kAnalogOffRefusal);
}

// uses-cert: stamp GOLD C1CD-9DF2-6847-FA18
TEST_F(CommandFixture, TheServicePublishesTheA2dpStateAndForgetsItOnShutDown)
{
    ready();
    board_.log.incoming = "+A2DPSTAT=4\r\n";
    askPairing();
    step();
    EXPECT_EQ(board_.link.a2dp(), A2dpState::Streaming);
    EXPECT_EQ(board_.link.pairing(), BtPairingState::Opening);
    service_.shutDown();
    EXPECT_EQ(board_.link.a2dp(), A2dpState::Unknown);
    EXPECT_EQ(board_.link.pairing(), BtPairingState::Closed);
}

// uses-cert: stamp GOLD BA61-80DC-1E90-48B2
TEST_F(CommandFixture, TheBodyOfPairNeverReachesTheModule)
{
    ready();
    askPairing(kHostileBody);
    converse(model_, bt1058_test::kManySteps);
    EXPECT_EQ(count(kPairOn), 1);
    for (const std::string& line : board_.log.written) {
        EXPECT_TRUE(isBoardLine(line)) << line;
    }
}

// uses-cert: stamp GOLD 199B-88B4-3F31-AC7B
TEST_F(CommandFixture, OverBleBothCommandsPassTheRouter)
{
    ble_maint::BleCommandRouter router{ble_maint::BleEndpoints{
        status_, status_, status_, {&status_, &pair_}}};
    ready();
    const auto state = router.run(CommandId::BtStatus, kHostileBody);
    EXPECT_EQ(state.status, HttpStatus::Ok);
    EXPECT_EQ(state.body, statusBody());
    const auto taken = router.run(CommandId::BtPair, kHostileBody);
    EXPECT_EQ(taken.body, kRequested);
    converse(model_, bt1058_test::kSettleSteps);
    EXPECT_EQ(count(kPairOn), 1);
}

}  // namespace
