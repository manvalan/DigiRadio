// uses-cert: stamp-file GOLD 7355-116A-4907-B069
/// @file
/// Order of the calls that set up and take down the maintenance link.

#include "ble_shell/protocomm_link.hpp"

namespace ble_shell {

// uses-cert: stamp GOLD 28C3-1E3F-EDEF-DDF1
ProtocommLink::ProtocommLink(IProtocommApi& api,
                             ble_maint::BleCommandRouter& router,
                             ble_maint::SessionGate& gate) noexcept
    : api_(api),
      gate_(gate),
      bindings_{{{&router, commands::CommandId::Status},
                 {&router, commands::CommandId::WifiSet},
                 {&router, commands::CommandId::SafeRestart},
                 {&router, commands::CommandId::BtStatus},
                 {&router, commands::CommandId::BtPair}}}
{
}

// uses-cert: stamp GOLD 7D30-69EA-8AB0-E3D2
std::expected<void, ble_maint::TransportError> ProtocommLink::start(
    const ble_maint::PasswordRecord& record)
{
    stopStack();
    const auto salt = record.salt();
    const auto verifier = record.verifier();
    salt_.assign(salt.begin(), salt.end());
    verifier_.assign(verifier.begin(), verifier.end());
    startStack();
    if (!up_) {
        return std::unexpected(ble_maint::TransportError::StartFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 80A8-5F25-7442-FBA3
std::expected<void, ble_maint::TransportError> ProtocommLink::advertise(
    ble_maint::AdvertisingMode mode, core::Delay<core::ms> interval)
{
    static_cast<void>(interval);
    if (mode == ble_maint::AdvertisingMode::Off) {
        stopStack();
        return {};
    }
    if (!up_ && !salt_.empty()) {
        startStack();
    }
    if (!up_) {
        return std::unexpected(ble_maint::TransportError::StartFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 22B5-ED51-A413-5796
void ProtocommLink::stop()
{
    stopStack();
    salt_.clear();
    verifier_.clear();
}

// uses-cert: stamp GOLD 53DD-AE7F-AA80-5C00
void ProtocommLink::startStack()
{
    api_.create();
    up_ = api_.created();
    if (up_ && !configureStack()) {
        stopStack();
    }
}

// uses-cert: stamp GOLD 55C1-7458-AF68-2C6E
bool ProtocommLink::configureStack()
{
    return api_.startBle() == StepResult::Done &&
           api_.setVersion() == StepResult::Done &&
           api_.setSecurity(SrpKeys{salt_, verifier_}) == StepResult::Done &&
           addCommandEndpoints() &&
           api_.registerSessionHandler(gate_) == StepResult::Done;
}

// uses-cert: stamp GOLD FB3A-61C3-27F3-28F5
bool ProtocommLink::addCommandEndpoints()
{
    for (std::size_t index = 0; index < bindings_.size(); ++index) {
        if (api_.addEndpoint(kCommandNames[index], bindings_[index]) !=
            StepResult::Done) {
            return false;
        }
    }
    return true;
}

// uses-cert: stamp GOLD 64CA-B04D-1DD1-9549
void ProtocommLink::stopStack()
{
    if (!up_) {
        return;
    }
    const StepResult unregistered = api_.unregisterSessionHandler();
    const StepResult stopped = api_.stopBle();
    api_.destroy();
    up_ = false;
    lastStopClean_ =
        unregistered == StepResult::Done && stopped == StepResult::Done;
}

// uses-cert: stamp GOLD 42D3-8791-3054-FDED
bool ProtocommLink::stoppedCleanly() const noexcept
{
    return lastStopClean_;
}

}  // namespace ble_shell
