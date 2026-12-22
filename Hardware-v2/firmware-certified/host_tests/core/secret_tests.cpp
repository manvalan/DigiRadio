// uses-cert: stamp-file GOLD B8C6-1E70-06EE-2713
/// @file
/// Host tests of the secret text: limits, moves and zeroing.

#include <algorithm>
#include <array>
#include <cstddef>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

#include <gtest/gtest.h>

#include "core/secret.hpp"
#include "secret_test_constants.hpp"

namespace {

using namespace core;
using namespace core_test;

using Passphrase = Secret<kSecretCapacity>;

static_assert(!std::is_copy_constructible_v<Passphrase>);
static_assert(!std::is_copy_assignable_v<Passphrase>);
static_assert(std::is_nothrow_move_constructible_v<Passphrase>);
static_assert(std::is_nothrow_move_assignable_v<Passphrase>);
static_assert(!std::is_default_constructible_v<Passphrase>);
static_assert(!std::is_convertible_v<Passphrase, std::string_view>);

/// Whether every byte of the text the pointer showed is now zero.
// uses-cert: stamp GOLD A77A-3683-B51C-AE4A
bool isZeroed(const char *bytes, std::size_t count)
{
    return std::all_of(bytes, bytes + count,
                       [](char byte) { return byte == '\0'; });
}

/// Whether the raw storage still spells the text somewhere.
template <typename Storage>
// uses-cert: stamp GOLD 7199-D945-01CF-B250
bool spells(const Storage &storage, std::string_view text)
{
    return !std::ranges::search(storage, text).empty();
}

// uses-cert: stamp GOLD E0E8-471F-1FF2-5AC0
TEST(Secret, KeepsTheTextItWasMadeFrom)
{
    const auto secret = Passphrase::make(kPassphrase);
    ASSERT_TRUE(secret.has_value());
    EXPECT_EQ(secret->view(), kPassphrase);
    EXPECT_EQ(secret->length(), sizeOf(kPassphrase));
}

// uses-cert: stamp GOLD 0A25-E3F9-3B33-A97A
TEST(Secret, AcceptsItsCapacityAndRefusesOneByteMore)
{
    EXPECT_EQ(Passphrase::make(kFullPassphrase)->view(), kFullPassphrase);
    EXPECT_EQ(Passphrase::make(kTooLongPassphrase).error(),
              SecretError::TooLong);
}

// uses-cert: stamp GOLD 1910-8711-FA98-AEA7
TEST(Secret, ZeroesTheSourceOfAMove)
{
    Passphrase source = Passphrase::make(kPassphrase).value();
    const char *const left = source.view().data();
    const Passphrase target = std::move(source);
    EXPECT_EQ(target.view(), kPassphrase);
    EXPECT_TRUE(source.view().empty());
    EXPECT_TRUE(isZeroed(left, kPassphrase.size()));
}

// uses-cert: stamp GOLD C43B-80B6-FD8B-8807
TEST(Secret, ReplacesItsTextOnMoveAssignment)
{
    Passphrase source = Passphrase::make(kOtherPassphrase).value();
    Passphrase target = Passphrase::make(kPassphrase).value();
    const char *const left = source.view().data();
    target = std::move(source);
    EXPECT_EQ(target.view(), kOtherPassphrase);
    EXPECT_TRUE(source.view().empty());
    EXPECT_TRUE(isZeroed(left, kOtherPassphrase.size()));
}

// uses-cert: stamp GOLD B557-C02D-757C-2F6B
TEST(Secret, SurvivesBeingMovedIntoItself)
{
    Passphrase secret = Passphrase::make(kPassphrase).value();
    Passphrase &same = secret;
    secret = std::move(same);
    EXPECT_EQ(secret.view(), kPassphrase);
}

// uses-cert: stamp GOLD 067F-A376-6B3E-1261
TEST(Secret, ZeroesItsBytesWhenDestroyed)
{
    alignas(Passphrase) std::array<char, sizeof(Passphrase)> storage{};
    Passphrase *const secret = ::new (storage.data())
        Passphrase(Passphrase::make(kPassphrase).value());
    ASSERT_TRUE(spells(storage, kPassphrase));
    std::destroy_at(secret);
    EXPECT_FALSE(spells(storage, kPassphrase));
}

}  // namespace
