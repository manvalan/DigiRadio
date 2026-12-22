// uses-cert: stamp-file GOLD CEF9-95EB-F8DA-B16D
/// @file
/// The reading back of the pairings of the module, looking for one address.
#pragma once

#include <optional>
#include <string>

#include "bt1058/bt_event.hpp"
#include "bt1058/bt_speaker_types.hpp"

namespace bt1058 {

/// Reads the +PLIST lines up to +PLIST=E. It is tolerant: any line that
/// holds the address counts as the pairing still there.
// uses-cert: stamp GOLD 74FB-418E-6376-11C3
class BtPairedList {
public:
    /// Looks for the address.
    explicit BtPairedList(const BtMac& mac);

    /// A new list is coming.
    void restart() noexcept;

    /// Takes a line of the module.
    void onEvent(const BtEvent& event);

    /// The list ended and did not hold the address.
    [[nodiscard]] bool confirmsGone() const noexcept;

    /// The list ended and holds the address.
    [[nodiscard]] bool stillHolds() const noexcept;

    /// Where the address is, when the module told a position to remove.
    [[nodiscard]] std::optional<int> index() const noexcept;

private:
    std::string mac_;
    bool ended_ = false;
    bool held_ = false;
    std::optional<int> index_;
};

}  // namespace bt1058
