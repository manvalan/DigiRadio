// uses-cert: stamp-file GOLD E004-1B93-7801-0923
/// @file
/// Port to the name of the access point the safe image opens.
#pragma once

#include <expected>
#include <string>
#include <utility>

#include "api/port_failure.hpp"
#include "core/ids.hpp"

namespace api {

/// The network name of the safe image of this radio.
// uses-cert: stamp GOLD BF7F-2D35-76AD-99D6
class SafeApName {
public:
    /// The name safe_mode.cpp builds from the softAP MAC address.
    [[nodiscard]] static SafeApName ofSoftApMac(const core::MacAddress& mac);

    /// The text of the name.
    // uses-cert: stamp GOLD 295D-F926-3F10-22E4
    [[nodiscard]] const std::string& text() const noexcept { return text_; }

private:
    /// Keeps a name already built.
    // uses-cert: stamp GOLD 13B2-B546-797D-19D3
    explicit SafeApName(std::string text) : text_(std::move(text)) {}

    std::string text_;
};

/// The safe access point of this radio. A read changes nothing.
// uses-cert: stamp GOLD 3C51-8F2B-B38C-4050
class ISafeAccessPointName {
public:
    /// Lets the concrete port release its resources.
    virtual ~ISafeAccessPointName() = default;

    /// Its name.
    [[nodiscard]] virtual std::expected<SafeApName, PortFailure>
    name() const = 0;
};

}  // namespace api
