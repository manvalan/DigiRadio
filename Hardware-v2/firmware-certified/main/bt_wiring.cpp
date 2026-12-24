// uses-cert: stamp-file GOLD 6DE9-D48B-0E30-9EB1
/// @file
/// The Bluetooth output of the board.
#include "bt_wiring.hpp"

#include <cstdint>
#include <utility>

#include "boot_shell/nvs_namespaces.hpp"
#include "audio_wiring.hpp"
#include "bt_constants.hpp"
#include "wiring.hpp"

namespace firmware {

// uses-cert: stamp GOLD C92E-FA07-B798-1BDA
BtProfileStore::BtProfileStore(boot_shell::IEspNvsApi& nvs)
    : blobs{nvs, boot_shell::kBluetoothNamespace}
{
}

/// RESET and SYS_CTRL are the objects of the analog bank, the ones the gate
/// floats.
// uses-cert: stamp GOLD B482-958E-2501-4950
BtSide::BtSide(PlatformSide& side, const core::IMonotonicClock& uptime)
    : uart(platform::UartPortId::Bluetooth),
      analog(side.gate),
      pins(side.analog.at<platform::kPinBtReset.value()>(),
           side.analog.at<platform::kPinBtSysCtrl.value()>(), analog,
           uptime)
{
}

namespace {

/// UART1 on the TX and RX pins of the module, without flow control.
// uses-cert: stamp GOLD 0530-EF5C-804D-D394
platform::PlatformResult<platform::UartLinkConfig> btLink()
{
    return platform::UartLinkConfig::make(platform::UartLinkFields{
        .port = platform::UartPort{static_cast<std::uint8_t>(
            platform::UartPortId::Bluetooth)},
        .tx = platform::GpioNumber{platform::kPinBtUartTx.value()},
        .rx = platform::GpioNumber{platform::kPinBtUartRx.value()},
        .baud = kBtUartBaud,
        .rxBuffer = kBtUartRxBuffer});
}

/// The driver of UART1, installed with its lines released; empty when the
/// link or the driver is refused.
// uses-cert: stamp GOLD 8C30-28A1-1DA4-CE0B
std::optional<platform_shell::IdfUartLines> installedLines()
{
    const auto link = btLink();
    if (!link) {
        return std::nullopt;
    }
    auto installed = platform_shell::IdfUartLines::install(*link);
    if (!installed) {
        return std::nullopt;
    }
    return std::move(*installed);
}

/// The run state of the DSP; none when its program did not parse, and then
/// the settings of the module wait for good.
// uses-cert: stamp GOLD 1D7B-8413-9D55-9490
const dsp::IDspRunState* dspRunState(const Board& board)
{
    const auto& running = board.services.audio.dsp.started.running;
    return running ? &*running : nullptr;
}

/// Builds the service over the board, with the view of the DSP clock it
/// looks at; the lines and the memo must be there.
// uses-cert: stamp GOLD C046-7B6A-18C4-62A3
void buildService(Board& board)
{
    BtSide& bt = board.services.audio.bt;
    Bluetooth& module = board.base.bluetooth;
    bt.work.dspClock.emplace(dspRunState(board));
    bt.service.emplace(bt1058::Bt1058ServiceParts{
        bt.uart, *bt.lines, bt.pins,
        bt1058::BtBoardViews{bt.analog, *bt.work.dspClock}, module.status,
        bt1058::BtMailboxes{module.pairRequest, module.jobs},
        bt1058::BtServiceRecords{
            module.cells.state, bt1058::SpeakerWatch{module.cells.listening},
            &bt.profile->memo}});
}

/// The plan of the Bluetooth task.
// uses-cert: stamp GOLD FC9D-A0DB-9D00-CFD8
boot_shell::PeriodicPlan btPlan()
{
    return boot_shell::PeriodicPlan{kBtTaskId, kBtTaskName,
                                    kBtTaskStackWords, kBtTaskPriority,
                                    kBtPeriod};
}

}  // namespace

// uses-cert: stamp GOLD D4E3-5740-208D-4445
void startBluetooth(Board& board)
{
    BtSide& bt = board.services.audio.bt;
    auto lines = installedLines();
    if (!lines) {
        return;
    }
    bt.lines.emplace(std::move(*lines));
    bt.profile.emplace(board.seams.storage.nvs);
    buildService(board);
    bt.work.body.emplace(*bt.service, board.base.bluetooth.speaker.reconnect);
    Link& link = board.base.link;
    bt.work.task.emplace(
        link.tasks,
        boot_shell::PeriodicParts{*bt.work.body, link.monitor, link.clock,
                                  link.delay, board.supervision.run},
        btPlan());
    static_cast<void>(bt.work.task->start());
}

}  // namespace firmware
