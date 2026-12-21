// uses-cert: stamp-file GOLD 56BB-D734-68B2-05D9
/// @file
/// Host tests of the maintenance password: limits, alphabet and wiping.

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <expected>
#include <format>
#include <new>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

#include <gtest/gtest.h>

#include "ble_maint/ble_constants.hpp"
#include "ble_maint/maintenance_password.hpp"

namespace {

using ble_maint::MaintenancePassword;
using ble_maint::PasswordError;

/// A password with a distinctive text, to look for it after destruction.
constexpr std::string_view kSecretText = "correct horse battery";

/// Text of the given length made of the letter a.
// uses-cert: stamp GOLD 02A9-76F2-2096-118D
std::string textOfLength(std::size_t length)
{
    return std::string(length, 'a');
}

/// True when the text is accepted as a maintenance password.
// uses-cert: stamp GOLD E135-695B-949D-78DA
bool accepted(std::string_view text)
{
    return MaintenancePassword::create(text).has_value();
}

/// The reason the text is refused, or nothing when it is accepted.
// uses-cert: stamp GOLD 876D-D3A7-9F01-1E8D
std::optional<PasswordError> refusalOf(std::string_view text)
{
    const auto result = MaintenancePassword::create(text);
    if (result) {
        return std::nullopt;
    }
    return result.error();
}

}  // namespace

// Concepts that prove the password cannot be copied, converted or printed.
static_assert(!std::is_copy_constructible_v<MaintenancePassword>);
static_assert(!std::is_copy_assignable_v<MaintenancePassword>);
static_assert(std::is_nothrow_move_constructible_v<MaintenancePassword>);
static_assert(!std::is_convertible_v<const MaintenancePassword&,
                                     std::string_view>);
static_assert(!std::formattable<MaintenancePassword, char>);

namespace {

template <typename Type>
// uses-cert: stamp GOLD 1F4D-8F1E-1165-8C59
concept Streamable = requires(std::ostream& out, const Type& value) {
    out << value;
};

static_assert(!Streamable<MaintenancePassword>);

}  // namespace

// uses-cert: stamp GOLD 62C3-EA32-2D98-6900
TEST(MaintenancePassword, ShortestAcceptedLengthIsAccepted)
{
    EXPECT_TRUE(accepted(textOfLength(ble_maint::kMinPasswordBytes)));
}

// uses-cert: stamp GOLD 5721-168A-6C7E-85A1
TEST(MaintenancePassword, OneByteBelowTheMinimumIsTooShort)
{
    EXPECT_EQ(refusalOf(textOfLength(ble_maint::kMinPasswordBytes - 1)),
              PasswordError::TooShort);
}

// uses-cert: stamp GOLD EA47-32EE-23AE-1B97
TEST(MaintenancePassword, EmptyTextIsTooShort)
{
    EXPECT_EQ(refusalOf(""), PasswordError::TooShort);
}

// uses-cert: stamp GOLD 250C-77EF-712A-282D
TEST(MaintenancePassword, LongestAcceptedLengthIsAccepted)
{
    EXPECT_TRUE(accepted(textOfLength(ble_maint::kMaxPasswordBytes)));
}

// uses-cert: stamp GOLD 10C8-BB33-E9D1-EA86
TEST(MaintenancePassword, OneByteAboveTheMaximumIsTooLong)
{
    EXPECT_EQ(refusalOf(textOfLength(ble_maint::kMaxPasswordBytes + 1)),
              PasswordError::TooLong);
}

// uses-cert: stamp GOLD 5A5D-0364-540F-530A
TEST(MaintenancePassword, ControlCharacterIsNotPrintable)
{
    std::string text(kSecretText);
    text.front() = static_cast<char>(ble_maint::kFirstPrintable - 1);
    EXPECT_EQ(refusalOf(text), PasswordError::NotPrintable);
}

// uses-cert: stamp GOLD 80FC-03DA-396B-3FBA
TEST(MaintenancePassword, DeleteCharacterIsNotPrintable)
{
    std::string text(kSecretText);
    text.front() = static_cast<char>(ble_maint::kLastPrintable + 1);
    EXPECT_EQ(refusalOf(text), PasswordError::NotPrintable);
}

// uses-cert: stamp GOLD C4ED-8196-A7C1-687B
TEST(MaintenancePassword, Utf8TextIsNotPrintable)
{
    EXPECT_EQ(refusalOf("correct hörse battery"),
              PasswordError::NotPrintable);
}

// uses-cert: stamp GOLD 4909-88B2-556E-B8B7
TEST(MaintenancePassword, SpaceIsAccepted)
{
    EXPECT_TRUE(accepted(kSecretText));
}

// uses-cert: stamp GOLD 4743-897D-1E71-DA59
TEST(MaintenancePassword, FirstAndLastPrintableBytesAreAccepted)
{
    std::string text = textOfLength(ble_maint::kMinPasswordBytes);
    text.front() = static_cast<char>(ble_maint::kFirstPrintable);
    text.back() = static_cast<char>(ble_maint::kLastPrintable);
    EXPECT_TRUE(accepted(text));
}

// uses-cert: stamp GOLD D751-501A-A23B-07C1
TEST(MaintenancePassword, RevealReturnsTheParsedText)
{
    const auto password = MaintenancePassword::create(kSecretText);
    ASSERT_TRUE(password.has_value());
    EXPECT_EQ(password->reveal(), kSecretText);
}

// uses-cert: stamp GOLD 1B15-AF03-7BDD-9DC9
TEST(MaintenancePassword, MovedFromPasswordRevealsNothing)
{
    auto parsed = MaintenancePassword::create(kSecretText);
    ASSERT_TRUE(parsed.has_value());
    const MaintenancePassword moved = std::move(*parsed);
    EXPECT_EQ(moved.reveal(), kSecretText);
    EXPECT_TRUE(parsed->reveal().empty());
}

// uses-cert: stamp GOLD 2359-01DF-6B5C-3DD7
TEST(MaintenancePassword, DestructionErasesTheBuffer)
{
    auto parsed = MaintenancePassword::create(kSecretText);
    ASSERT_TRUE(parsed.has_value());
    alignas(MaintenancePassword)
        std::array<char, sizeof(MaintenancePassword)> storage{};
    MaintenancePassword* placed =
        new (storage.data()) MaintenancePassword(std::move(*parsed));
    placed->~MaintenancePassword();
    EXPECT_EQ(std::search(storage.begin(), storage.end(), kSecretText.begin(),
                          kSecretText.end()),
              storage.end());
}
