// uses-cert: stamp-file GOLD 72F0-0F51-C8C1-6FB8
/// @file
/// The question of the firmware of the BT1058.

#include "bt1058/bt_module_identity.hpp"

#include "bt1058/bt_at_line.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD EC36-2D2F-B238-782A
void BtModuleIdentity::ask() noexcept
{
    action_ = ReconcileAction::Send;
    firmware_ = UnknownFirmware{};
}

// uses-cert: stamp GOLD 74BA-1ED9-C560-0AE8
void BtModuleIdentity::markSent() noexcept
{
    if (action_ == ReconcileAction::Send) {
        action_ = ReconcileAction::AwaitReply;
    }
}

// uses-cert: stamp GOLD 9683-5448-824B-26E2
void BtModuleIdentity::onLine(const BtEvent& event)
{
    if (action_ == ReconcileAction::AwaitReply &&
        event.kind == BtEventKind::Banner) {
        firmware_ = parseModuleFirmware(event.text);
    }
}

// uses-cert: stamp GOLD 036D-4E6E-143C-39DB
void BtModuleIdentity::conclude() noexcept { action_ = ReconcileAction::Done; }

// uses-cert: stamp GOLD C6E5-4650-E878-361E
ReconcileAction BtModuleIdentity::action() const noexcept
{
    return action_;
}

// uses-cert: stamp GOLD 7FAB-D9CB-6331-AEF7
std::string_view BtModuleIdentity::lineToSend() const noexcept
{
    return action_ == ReconcileAction::Send ? atLine(BtAtCommand::Version)
                                            : std::string_view{};
}

// uses-cert: stamp GOLD 2CFE-01CA-882D-BD5F
const ModuleFirmware& BtModuleIdentity::firmware() const noexcept
{
    return firmware_;
}

}  // namespace bt1058
