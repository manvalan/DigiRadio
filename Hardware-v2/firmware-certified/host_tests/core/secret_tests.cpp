// uses-cert: stamp-file GOLD 7E8D-1F26-4435-13E0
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
// uses-cert: stamp GOLD 8633-E350-CEC2-DD23
bool isZeroed(const char *bytes, std::size_t count)
{
    return std::all_of(bytes, bytes + count,
                       [](char byte) { return byte == '\0'; });
}

/// Whether the raw storage still spells the text somewhere.
template <typename Storage>
// uses-cert: stamp GOLD 6666-E0A1-135E-6CD0
bool spells(const Storage &storage, std::string_view text)
{
    return !std::ranges::search(storage, text).empty();
}

// uses-cert: stamp GOLD C56F-6D2B-10F1-7F8E
TEST(Secret, KeepsTheTextItWasMadeFrom)
{
    const auto secret = Passphrase::make(kPassphrase);
    ASSERT_TRUE(secret.has_value());
    EXPECT_EQ(secret->view(), kPassphrase);
    EXPECT_EQ(secret->length(), sizeOf(kPassphrase));
}

// uses-cert: stamp GOLD DABF-0B94-5AC2-895C
TEST(Secret, AcceptsItsCapacityAndRefusesOneByteMore)
{
    EXPECT_EQ(Passphrase::make(kFullPassphrase)->view(), kFullPassphrase);
    EXPECT_EQ(Passphrase::make(kTooLongPassphrase).error(),
              SecretError::TooLong);
}

// uses-cert: stamp GOLD 4144-B8FF-E941-EC41
TEST(Secret, ZeroesTheSourceOfAMove)
{
    Passphrase source = Passphrase::make(kPassphrase).value();
    const char *const left = source.view().data();
    const Passphrase target = std::move(source);
    EXPECT_EQ(target.view(), kPassphrase);
    EXPECT_TRUE(source.view().empty());
    EXPECT_TRUE(isZeroed(left, kPassphrase.size()));
}

// uses-cert: stamp GOLD C224-EFA0-8CDC-6D57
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

// uses-cert: stamp GOLD 666B-221E-449B-4F06
TEST(Secret, SurvivesBeingMovedIntoItself)
{
    Passphrase secret = Passphrase::make(kPassphrase).value();
    Passphrase &same = secret;
    secret = std::move(same);
    EXPECT_EQ(secret.view(), kPassphrase);
}

// uses-cert: stamp GOLD E12E-E305-0100-77DD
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
