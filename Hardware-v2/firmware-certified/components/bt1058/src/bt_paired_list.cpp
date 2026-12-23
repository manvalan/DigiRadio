// uses-cert: stamp-file GOLD 32B5-B37A-EE2C-8725
/// @file
/// The reading back of the pairings of the module.

#include "bt1058/bt_paired_list.hpp"

#include "bt1058/bt_speaker_constants.hpp"
#include "bt1058/bt_speaker_lines.hpp"

namespace bt1058 {

// uses-cert: stamp GOLD 04D2-2353-7014-C835
BtPairedList::BtPairedList(const BtMac& mac) : mac_(btMacText(mac)) {}

// uses-cert: stamp GOLD 32C4-1A58-41FA-ACA1
void BtPairedList::restart() noexcept
{
    ended_ = false;
    held_ = false;
    index_.reset();
}

// uses-cert: stamp GOLD 85D0-6C00-41FA-AE91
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

// uses-cert: stamp GOLD 905F-76FF-3FB6-FB7F
bool BtPairedList::confirmsGone() const noexcept { return ended_ && !held_; }

// uses-cert: stamp GOLD 4D66-E740-BA70-5B3E
bool BtPairedList::stillHolds() const noexcept { return ended_ && held_; }

// uses-cert: stamp GOLD E72F-67B9-B57C-70C2
std::optional<int> BtPairedList::index() const noexcept { return index_; }

}  // namespace bt1058
