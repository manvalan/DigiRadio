// uses-cert: stamp-file GOLD A853-F846-9067-4AB2
/// @file
/// The question of the firmware of the BT1058.

#include "bt1058/bt_module_identity.hpp"

#include "bt1058/bt_at_line.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD A927-334C-5BDA-9462
void BtModuleIdentity::ask() noexcept
{
    action_ = ReconcileAction::Send;
    firmware_ = UnknownFirmware{};
}

// uses-cert: stamp GOLD 3E93-99F5-B656-B02C
void BtModuleIdentity::markSent() noexcept
{
    if (action_ == ReconcileAction::Send) {
        action_ = ReconcileAction::AwaitReply;
    }
}

// uses-cert: stamp GOLD 086F-CCEB-487F-EE83
void BtModuleIdentity::onLine(const BtEvent& event)
{
    if (action_ == ReconcileAction::AwaitReply &&
        event.kind == BtEventKind::Banner) {
        firmware_ = parseModuleFirmware(event.text);
    }
}

// uses-cert: stamp GOLD 7E09-65D6-9BD1-2B14
void BtModuleIdentity::conclude() noexcept { action_ = ReconcileAction::Done; }

// uses-cert: stamp GOLD A4B7-9BB4-4D25-87E4
ReconcileAction BtModuleIdentity::action() const noexcept
{
    return action_;
}

// uses-cert: stamp GOLD A81B-83BA-288D-6368
std::string_view BtModuleIdentity::lineToSend() const noexcept
{
    return action_ == ReconcileAction::Send ? atLine(BtAtCommand::Version)
                                            : std::string_view{};
}

// uses-cert: stamp GOLD 9F4C-38D8-D82B-C34F
const ModuleFirmware& BtModuleIdentity::firmware() const noexcept
{
    return firmware_;
}

}  // namespace bt1058
