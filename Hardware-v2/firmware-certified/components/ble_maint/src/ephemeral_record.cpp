// uses-cert: stamp-file GOLD 3B41-E6A9-CD37-E9C0
/// @file
/// The random record of the trial image: drawn, built once, then published.

#include "ble_maint/ephemeral_record.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <utility>

#include "ble_maint/ble_trial_constants.hpp"
#include "ble_maint/maintenance_password.hpp"

namespace ble_maint {

namespace {

/// Letters the random password is drawn from, without the terminator.
constexpr std::string_view kAlphabet{kBleTrialAlphabet};

/// Erases the bytes; volatile stores are not optimised away.
// uses-cert: stamp GOLD 3B5B-DC52-72E6-3D4C
void erase(std::span<char> text) noexcept
{
    volatile char* bytes = text.data();
    for (std::size_t index = 0; index < text.size(); ++index) {
        bytes[index] = '\0';
    }
}

/// A password of random letters that nobody is told, or nothing when the
/// random source fails. The text is erased once the password holds it.
// uses-cert: stamp GOLD C4E8-6B37-1E41-4BA8
std::optional<MaintenancePassword> randomPassword(IRandomSource& random)
{
    std::array<std::uint8_t, kBleTrialPasswordBytes> draws{};
    if (!random.fill(draws)) {
        return std::nullopt;
    }
    std::array<char, kBleTrialPasswordBytes> text{};
    for (std::size_t index = 0; index < text.size(); ++index) {
        text[index] = kAlphabet[draws[index] % kAlphabet.size()];
    }
    draws.fill(0);
    auto password = MaintenancePassword::create({text.data(), text.size()});
    erase(text);
    if (!password) {
        return std::nullopt;
    }
    return std::move(*password);
}

}  // namespace

// uses-cert: stamp GOLD B158-BC6C-2CAC-39F3
EphemeralRecord::EphemeralRecord(const PasswordRecordFactory& factory,
                                 IRandomSource& random) noexcept
    : factory_(factory), random_(random)
{
}

/// One writer, the HTTP task: the record is complete before ready_ says so.
// uses-cert: stamp GOLD 5E76-8B96-EA72-AB6E
std::expected<void, StoreError> EphemeralRecord::prepare()
{
    if (ready_.load(std::memory_order_relaxed)) {
        return {};
    }
    record_ = build();
    if (!record_) {
        return std::unexpected(StoreError::ReadFailed);
    }
    ready_.store(true, std::memory_order_release);
    return {};
}

// uses-cert: stamp GOLD 0AFB-D288-CB0A-9B5C
const PasswordRecord* EphemeralRecord::record() const noexcept
{
    return ready_.load(std::memory_order_acquire) ? &*record_ : nullptr;
}

// uses-cert: stamp GOLD A845-F8A4-0276-267F
std::optional<PasswordRecord> EphemeralRecord::build()
{
    const auto password = randomPassword(random_);
    if (!password) {
        return std::nullopt;
    }
    const auto record = factory_.create(*password);
    if (!record) {
        return std::nullopt;
    }
    return *record;
}

}  // namespace ble_maint
