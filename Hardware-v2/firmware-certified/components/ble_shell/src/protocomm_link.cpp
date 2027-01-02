// uses-cert: stamp-file GOLD E587-CD3E-A40A-4C68
/// @file
/// Order of the calls that set up and take down the maintenance link.

#include "ble_shell/protocomm_link.hpp"

namespace ble_shell {

// uses-cert: stamp GOLD 1C1C-2EE1-EB39-5B69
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

// uses-cert: stamp GOLD E034-98B1-3F55-3B12
std::expected<void, ble_maint::TransportError> ProtocommLink::start(
    const ble_maint::PasswordRecord& record)
{
    release();
    if (stage_ != Stage::Down) {
        return std::unexpected(ble_maint::TransportError::StartFailed);
    }
    const auto salt = record.salt();
    const auto verifier = record.verifier();
    salt_.assign(salt.begin(), salt.end());
    verifier_.assign(verifier.begin(), verifier.end());
    return startStack();
}

// uses-cert: stamp GOLD EE63-7200-5159-9221
std::expected<void, ble_maint::TransportError> ProtocommLink::advertise(
    ble_maint::AdvertisingMode mode, core::Delay<core::ms> interval)
{
    static_cast<void>(interval);
    if (mode == ble_maint::AdvertisingMode::Off) {
        release();
        if (stage_ != Stage::Down) {
            return std::unexpected(ble_maint::TransportError::NotReady);
        }
        return {};
    }
    if (stage_ == Stage::Down && !salt_.empty()) {
        return startStack();
    }
    if (stage_ != Stage::Up) {
        return std::unexpected(ble_maint::TransportError::StartFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 0765-4D95-CE2A-D10C
void ProtocommLink::stop()
{
    release();
    // protocomm points at the keys of a stack that is still up.
    if (stage_ == Stage::Down) {
        salt_.clear();
        verifier_.clear();
    }
}

// uses-cert: stamp GOLD 233C-65BB-CFA2-4D61
std::expected<void, ble_maint::TransportError> ProtocommLink::startStack()
{
    api_.create();
    if (!api_.created()) {
        return std::unexpected(ble_maint::TransportError::StartFailed);
    }
    if (api_.registerSessionHandler(gate_) != StepResult::Done) {
        api_.destroy();
        return std::unexpected(ble_maint::TransportError::NoEventLoop);
    }
    if (api_.startBle() != StepResult::Done) {
        abandon();
        return std::unexpected(ble_maint::TransportError::StartFailed);
    }
    stage_ = configureStack() ? Stage::Up : Stage::Unfinished;
    if (stage_ != Stage::Up) {
        return std::unexpected(ble_maint::TransportError::StartFailed);
    }
    return {};
}

// uses-cert: stamp GOLD 8142-64A5-235C-C0AD
void ProtocommLink::release()
{
    if (stage_ != Stage::Down && api_.hostSynced()) {
        stopStack();
    }
}

// Only for an instance whose BLE did not start: there is nothing to stop.
// uses-cert: stamp GOLD 98EB-E652-075C-3296
void ProtocommLink::abandon()
{
    lastStopClean_ = api_.unregisterSessionHandler() == StepResult::Done;
    api_.destroy();
}

// uses-cert: stamp GOLD 1AD6-0C97-2CEB-AB17
bool ProtocommLink::configureStack()
{
    return api_.setVersion() == StepResult::Done &&
           api_.setSecurity(SrpKeys{salt_, verifier_}) == StepResult::Done &&
           addCommandEndpoints();
}

// uses-cert: stamp GOLD 6E74-9B04-0263-88AE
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

// uses-cert: stamp GOLD 7E57-22BF-8241-01C7
void ProtocommLink::stopStack()
{
    const StepResult unregistered = api_.unregisterSessionHandler();
    const StepResult stopped = api_.stopBle();
    api_.destroy();
    stage_ = Stage::Down;
    gate_.connectionChanged();
    lastStopClean_ =
        unregistered == StepResult::Done && stopped == StepResult::Done;
}

// uses-cert: stamp GOLD A9D0-B8FE-0A28-92B5
bool ProtocommLink::stoppedCleanly() const noexcept
{
    return lastStopClean_;
}

}  // namespace ble_shell
