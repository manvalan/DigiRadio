// uses-cert: stamp-file GOLD A242-8894-C8C1-65EB
/// @file
/// The reading back of the pairings of the module.

#include "bt1058/bt_paired_list.hpp"

#include "bt1058/bt_speaker_constants.hpp"
#include "bt1058/bt_speaker_lines.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 5BEE-FCCC-5A25-99D4
BtPairedList::BtPairedList(const BtMac& mac) : mac_(btMacText(mac)) {}

// uses-cert: stamp GOLD 9CC4-3E60-6671-EFC2
void BtPairedList::restart() noexcept
{
    ended_ = false;
    held_ = false;
    index_.reset();
}

// uses-cert: stamp GOLD D8C6-2E55-8E55-705A
void BtPairedList::onEvent(const BtEvent& event)
{
    if (event.key != kKeyPairedList) {
        return;
    }
    if (event.text == kListEnd) {
        ended_ = true;
    } else if (event.text.find(mac_) != std::string::npos) {
        held_ = true;
        index_ = pairedIndex(event.text);
    }
}

// uses-cert: stamp GOLD 5AC6-F207-9AF7-2E44
bool BtPairedList::confirmsGone() const noexcept { return ended_ && !held_; }

// uses-cert: stamp GOLD 835C-DE6A-2C44-5ACC
bool BtPairedList::stillHolds() const noexcept { return ended_ && held_; }

// uses-cert: stamp GOLD C568-8B54-8B54-1788
std::optional<int> BtPairedList::index() const noexcept { return index_; }

}  // namespace bt1058
