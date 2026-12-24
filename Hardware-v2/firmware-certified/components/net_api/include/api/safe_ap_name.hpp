// uses-cert: stamp-file GOLD C0A6-A272-2BC1-531B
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
// uses-cert: stamp GOLD B480-15C3-8BF5-FFCA
class SafeApName {
public:
    /// The name safe_mode.cpp builds from the softAP MAC address.
    [[nodiscard]] static SafeApName ofSoftApMac(const core::MacAddress& mac);

    /// The text of the name.
    // uses-cert: stamp GOLD 82D1-9256-17D3-FD19
    [[nodiscard]] const std::string& text() const noexcept { return text_; }

private:
    /// Keeps a name already built.
    // uses-cert: stamp GOLD 99BB-59EB-70AA-5614
    explicit SafeApName(std::string text) : text_(std::move(text)) {}

    std::string text_;
};

/// The safe access point of this radio. A read changes nothing.
// uses-cert: stamp GOLD A69F-968D-9BDB-2CC4
class ISafeAccessPointName {
public:
    /// Lets the concrete port release its resources.
    virtual ~ISafeAccessPointName() = default;

    /// Its name.
    [[nodiscard]] virtual std::expected<SafeApName, PortFailure>
    name() const = 0;
};

}  // namespace api
