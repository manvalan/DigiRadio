// uses-cert: stamp-file GOLD 24F8-D0A1-C24F-7644
/// @file
/// Health member of the password record: it tells a record written by a newer
/// firmware apart from the states of the BLE.
#pragma once

#include <atomic>
#include <expected>
#include <optional>
#include <string>
#include <string_view>

#include "ble_maint/password_store.hpp"
#include "boot/health_section.hpp"

namespace ble_maint {

/// What the last load of the record found, written by the BLE task and read
/// by the HTTP task. The member is "newer_record" or null.
// uses-cert: stamp GOLD B6B1-F52C-372C-1181
class RecordHealthSection final : public boot::IHealthSection {
public:
    /// Knows of nothing wrong.
    RecordHealthSection() noexcept = default;

    /// Takes note of a load. A read failure says nothing about the record,
    /// so it changes nothing.
    void note(const std::expected<std::optional<PasswordRecord>, StoreError>&
                  loaded) noexcept;

    /// The name of the member.
    [[nodiscard]] std::string_view name() const override;

    /// The value of the member.
    [[nodiscard]] std::optional<std::string> renderValue() const override;

private:
    std::atomic<bool> newer_{false};
};

}  // namespace ble_maint
