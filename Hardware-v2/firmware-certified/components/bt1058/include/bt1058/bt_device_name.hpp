// uses-cert: stamp-file GOLD E843-F32E-918A-F502
/// @file
/// Name the BT1058 shows to other devices: checked once, then trusted.
#pragma once

#include <expected>
#include <string>
#include <string_view>

namespace bt1058 {

/// Reasons a text is refused as a device name.
enum class BtNameError {
    /// No bytes at all.
    Empty,
    /// More bytes than kBtNameMaxBytes.
    TooLong,
    /// A byte outside printable ASCII, or the field separator, which would
    /// let the name carry a second argument or a second command.
    BadCharacter,
};

/// A device name that is valid by construction, so that no line built from
/// it can carry anything but the name.
// uses-cert: stamp GOLD 6E94-D6BA-A7D4-6DC2
class BtDeviceName {
public:
    /// Checks the text and keeps it when it is a valid name.
    static std::expected<BtDeviceName, BtNameError> create(
        std::string_view text);

    /// The name, as it goes in the line.
    [[nodiscard]] std::string_view text() const noexcept;

private:
    explicit BtDeviceName(std::string_view text);

    std::string text_;
};

}  // namespace bt1058
