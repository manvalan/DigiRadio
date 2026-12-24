// uses-cert: stamp-file GOLD 824F-4838-8B47-88B2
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
#include "password_test_constants.hpp"

namespace {

using ble_maint::MaintenancePassword;
using ble_maint::PasswordError;

/// A password with a distinctive text, to look for it after destruction.
constexpr std::string_view kSecretText = "correct horse battery";

/// Text of the given length made of the letter a.
// uses-cert: stamp GOLD 1BD7-B6C2-BE7E-D988
std::string textOfLength(std::size_t length)
{
    return std::string(length, 'a');
}

/// True when the text is accepted as a maintenance password.
// uses-cert: stamp GOLD E455-CA99-8FB1-2223
bool accepted(std::string_view text)
{
    return MaintenancePassword::create(text).has_value();
}

/// The reason the text is refused, or nothing when it is accepted.
// uses-cert: stamp GOLD B5C0-6206-E399-5934
std::optional<PasswordError> refusalOf(std::string_view text)
{
    const auto result = MaintenancePassword::create(text);
    if (result) {
        return std::nullopt;
    }
    return result.error();
}

}  // namespace

// The production limits must be the approved ones: lowering the minimum to
// eight bytes, for instance, must stop the build.
static_assert(ble_maint::kMinPasswordBytes ==
              ble_maint_test::kApprovedMinPasswordBytes);
static_assert(ble_maint::kMaxPasswordBytes ==
              ble_maint_test::kApprovedMaxPasswordBytes);

// Concepts that prove the password cannot be copied, converted or printed.
static_assert(!std::is_copy_constructible_v<MaintenancePassword>);
static_assert(!std::is_copy_assignable_v<MaintenancePassword>);
static_assert(std::is_nothrow_move_constructible_v<MaintenancePassword>);
static_assert(!std::is_convertible_v<const MaintenancePassword&,
                                     std::string_view>);
static_assert(!std::formattable<MaintenancePassword, char>);

namespace {

template <typename Type>
// uses-cert: stamp GOLD FDF5-8C0E-7CD5-6FDE
concept Streamable = requires(std::ostream& out, const Type& value) {
    out << value;
};

static_assert(!Streamable<MaintenancePassword>);

}  // namespace

// uses-cert: stamp GOLD 7793-6662-9CF9-228E
TEST(MaintenancePassword, ShortestAcceptedLengthIsAccepted)
{
    EXPECT_TRUE(
        accepted(textOfLength(ble_maint_test::kApprovedMinPasswordBytes)));
}

// uses-cert: stamp GOLD DD02-3516-0E1C-3536
TEST(MaintenancePassword, OneByteBelowTheMinimumIsTooShort)
{
    const std::size_t oneBelow =
        ble_maint_test::kApprovedMinPasswordBytes - 1;
    EXPECT_EQ(refusalOf(textOfLength(oneBelow)), PasswordError::TooShort);
}

// uses-cert: stamp GOLD DB23-4EA8-0521-88CB
TEST(MaintenancePassword, EmptyTextIsTooShort)
{
    EXPECT_EQ(refusalOf(""), PasswordError::TooShort);
}

// uses-cert: stamp GOLD 7558-1C01-1FFF-487D
TEST(MaintenancePassword, LongestAcceptedLengthIsAccepted)
{
    EXPECT_TRUE(
        accepted(textOfLength(ble_maint_test::kApprovedMaxPasswordBytes)));
}

// uses-cert: stamp GOLD E02C-293D-7509-34D3
TEST(MaintenancePassword, OneByteAboveTheMaximumIsTooLong)
{
    const std::size_t oneAbove =
        ble_maint_test::kApprovedMaxPasswordBytes + 1;
    EXPECT_EQ(refusalOf(textOfLength(oneAbove)), PasswordError::TooLong);
}

// uses-cert: stamp GOLD EA02-FC42-B4D0-529C
TEST(MaintenancePassword, ControlCharacterIsNotPrintable)
{
    std::string text(kSecretText);
    text.front() = static_cast<char>(ble_maint::kFirstPrintable - 1);
    EXPECT_EQ(refusalOf(text), PasswordError::NotPrintable);
}

// uses-cert: stamp GOLD 364B-E9E3-0432-4770
TEST(MaintenancePassword, DeleteCharacterIsNotPrintable)
{
    std::string text(kSecretText);
    text.front() = static_cast<char>(ble_maint::kLastPrintable + 1);
    EXPECT_EQ(refusalOf(text), PasswordError::NotPrintable);
}

// uses-cert: stamp GOLD 61D5-1F6D-1516-ACE5
TEST(MaintenancePassword, Utf8TextIsNotPrintable)
{
    EXPECT_EQ(refusalOf("correct hörse battery"),
              PasswordError::NotPrintable);
}

// uses-cert: stamp GOLD CAF2-6060-48A8-0F73
TEST(MaintenancePassword, SpaceIsAccepted)
{
    EXPECT_TRUE(accepted(kSecretText));
}

// uses-cert: stamp GOLD 24E7-6D34-A284-6415
TEST(MaintenancePassword, FirstAndLastPrintableBytesAreAccepted)
{
    std::string text = textOfLength(ble_maint_test::kApprovedMinPasswordBytes);
    text.front() = static_cast<char>(ble_maint::kFirstPrintable);
    text.back() = static_cast<char>(ble_maint::kLastPrintable);
    EXPECT_TRUE(accepted(text));
}

// uses-cert: stamp GOLD 6A68-6007-9F27-1E5E
TEST(MaintenancePassword, RevealReturnsTheParsedText)
{
    const auto password = MaintenancePassword::create(kSecretText);
    ASSERT_TRUE(password.has_value());
    EXPECT_EQ(password->reveal(), kSecretText);
}

// uses-cert: stamp GOLD DE3C-B846-411C-9404
TEST(MaintenancePassword, MovedFromPasswordRevealsNothing)
{
    auto parsed = MaintenancePassword::create(kSecretText);
    ASSERT_TRUE(parsed.has_value());
    const MaintenancePassword moved = std::move(*parsed);
    EXPECT_EQ(moved.reveal(), kSecretText);
    EXPECT_TRUE(parsed->reveal().empty());
}

// uses-cert: stamp GOLD A9E0-D585-BAA8-B415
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

namespace {

/// Longest password with a distinctive second half: a wipe that erased only
/// the first half of the buffer would leave this half behind.
// uses-cert: stamp GOLD 48A8-A553-2E7B-928A
std::string longestPasswordWithDistinctHalves()
{
    const std::size_t half = ble_maint_test::kApprovedMaxPasswordBytes / 2;
    return std::string(half, 'x') + std::string(half, 'y');
}

}  // namespace

// uses-cert: stamp GOLD C457-C8C5-F6AA-C8DE
TEST(MaintenancePassword, DestructionErasesTheWholeBufferOfTheLongestPassword)
{
    const std::string text = longestPasswordWithDistinctHalves();
    const std::string secondHalf =
        text.substr(ble_maint_test::kApprovedMaxPasswordBytes / 2);
    auto parsed = MaintenancePassword::create(text);
    ASSERT_TRUE(parsed.has_value());
    alignas(MaintenancePassword)
        std::array<char, sizeof(MaintenancePassword)> storage{};
    MaintenancePassword* placed =
        new (storage.data()) MaintenancePassword(std::move(*parsed));
    placed->~MaintenancePassword();
    EXPECT_EQ(std::search(storage.begin(), storage.end(), secondHalf.begin(),
                          secondHalf.end()),
              storage.end());
}

// uses-cert: stamp GOLD F45D-C98F-EE4D-F943
TEST(MaintenancePassword, MoveAssignmentErasesTheSource)
{
    auto source = MaintenancePassword::create(kSecretText);
    auto target = MaintenancePassword::create(textOfLength(
        ble_maint_test::kApprovedMinPasswordBytes));
    ASSERT_TRUE(source.has_value());
    ASSERT_TRUE(target.has_value());
    *target = std::move(*source);
    EXPECT_EQ(target->reveal(), kSecretText);
    EXPECT_TRUE(source->reveal().empty());
}
