// uses-cert: stamp-file GOLD 5C0B-D5A7-1AF0-52DD
/// @file
/// Tests of NvsBoardApSecret: the access point secret in NVS.
#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <new>
#include <span>
#include <string>

#include "boot_shell/esp_constants.hpp"
#include "boot_shell/nvs_board_ap_secret.hpp"
#include "boot_shell/nvs_namespaces.hpp"
#include "boot_shell/shell_constants.hpp"
#include "boot_shell/wiped_text.hpp"
#include "fake_esp_nvs_api.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::ApSecretError;
using boot_shell_test::FakeEspNvsApi;
using Buffer = boot_shell::WipedText<boot_shell::kBoardApPassBufferBytes>;

/// Fixture: an NVS fake that holds the secret as the tests need.
// uses-cert: stamp GOLD 8B40-3C94-8778-A3DB
class BoardApSecretFixture : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD E182-1624-696D-E7ED
    void store(const std::string& value)
    {
        nvs_.state.blobs.values[key()].assign(value.begin(), value.end());
    }

    // uses-cert: stamp GOLD 146E-8927-E34F-CF26
    void expectRefusal(ApSecretError reason)
    {
        const auto secret = source_.read();
        ASSERT_FALSE(secret.has_value());
        EXPECT_EQ(secret.error(), reason);
    }

    // uses-cert: stamp GOLD 2F8A-F004-9EDF-2CC0
    void expectWhole(const std::string& value)
    {
        store(value);
        const auto secret = source_.read();
        ASSERT_TRUE(secret.has_value());
        EXPECT_EQ(secret->view(), value);
    }

    // uses-cert: stamp GOLD AA9B-2584-6C97-BB5C
    static std::string key()
    {
        return std::string(boot_shell::kBoardApNamespace) + "/" +
               boot_shell::kBoardApPassKey;
    }

    FakeEspNvsApi nvs_;
    boot_shell::NvsBlobStore blobs_{nvs_, boot_shell::kBoardApNamespace};
    boot_shell::NvsBoardApSecret source_{blobs_};
};

}  // namespace

// uses-cert: stamp GOLD 1E25-E03D-2614-945E
TEST_F(BoardApSecretFixture, TheShortestPassphraseIsReadWhole)
{
    expectWhole(std::string(boot::kBoardApPassphraseMinBytes, 's'));
}

// uses-cert: stamp GOLD F54A-4488-1CC4-CD59
TEST_F(BoardApSecretFixture, TheLongestPassphraseIsReadWhole)
{
    expectWhole(std::string(boot::kBoardApPassphraseMaxBytes, 'l'));
}

// uses-cert: stamp GOLD BD88-AEFF-F45A-F428
TEST_F(BoardApSecretFixture, AMissingKeyIsAMissingPassphrase)
{
    expectRefusal(ApSecretError::Missing);
}

/// A board never provisioned has no namespace: a read-only open says so.
// uses-cert: stamp GOLD 6825-823C-91E5-79FA
TEST_F(BoardApSecretFixture, AMissingNamespaceIsAMissingPassphrase)
{
    nvs_.state.faults.open = boot_shell::kEspErrNvsNotFound;

    expectRefusal(ApSecretError::Missing);
}

// uses-cert: stamp GOLD 906B-F6A5-6ED3-265A
TEST_F(BoardApSecretFixture, AShortPassphraseIsRefused)
{
    store(std::string(boot::kBoardApPassphraseMinBytes - 1, 's'));

    expectRefusal(ApSecretError::Invalid);
}

// uses-cert: stamp GOLD 6707-325F-4262-D604
TEST_F(BoardApSecretFixture, AnOverlongPassphraseIsRefused)
{
    store(std::string(boot::kBoardApPassphraseMaxBytes + 1, 'l'));

    expectRefusal(ApSecretError::Invalid);
}

// uses-cert: stamp GOLD E40D-E6F8-92F9-3717
TEST_F(BoardApSecretFixture, AStoredControlByteIsRefused)
{
    store(std::string(boot::kBoardApPassphraseMinBytes, 's') + "\n");

    expectRefusal(ApSecretError::Invalid);
}

/// A namespace that cannot be opened is not a board without a secret.
// uses-cert: stamp GOLD DF5B-6CCA-33FC-C0FF
TEST_F(BoardApSecretFixture, AnUnopenableNamespaceIsUnavailable)
{
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;

    expectRefusal(ApSecretError::StoreUnavailable);
}

// uses-cert: stamp GOLD C9CD-B94D-505B-2EB6
TEST_F(BoardApSecretFixture, AnUnreadableValueIsUnavailable)
{
    nvs_.state.faults.get = boot_shell_test::kEspErrNvsFailed;

    expectRefusal(ApSecretError::StoreUnavailable);
}

// uses-cert: stamp GOLD A9E5-2B63-2321-B1F9
TEST_F(BoardApSecretFixture, ReadOpensItsNamespaceReadOnlyAndClosesIt)
{
    store(std::string(boot::kBoardApPassphraseMinBytes, 's'));

    static_cast<void>(source_.read());

    ASSERT_EQ(nvs_.state.openedNamespaces.size(), 1U);
    EXPECT_EQ(nvs_.state.openedNamespaces.front(),
              boot_shell::kBoardApNamespace);
    EXPECT_EQ(nvs_.state.counts.writes, 0);
    EXPECT_EQ(nvs_.state.counts.closes, 1);
}

// uses-cert: stamp GOLD 8C74-C2EE-F125-0168
TEST_F(BoardApSecretFixture, TheProductionMayWriteItsNamespace)
{
    EXPECT_TRUE(boot_shell::isProductionNamespace("board_ap"));
}

// uses-cert: stamp GOLD 0D43-6531-2FBD-7ABF
TEST_F(BoardApSecretFixture, ASavedPassphraseIsDurableAndReadBack)
{
    const std::string value(boot::kBoardApPassphraseMaxBytes, 'w');
    const auto passphrase = boot::parseBoardApPassphrase(value);

    ASSERT_TRUE(source_.save(*passphrase).has_value());

    EXPECT_EQ(nvs_.state.blobs.commits, 1);
    const auto secret = source_.read();
    ASSERT_TRUE(secret.has_value());
    EXPECT_EQ(secret->view(), value);
}

// uses-cert: stamp GOLD 4802-FCFA-1FB2-DC36
TEST_F(BoardApSecretFixture, AFailedCommitIsReported)
{
    nvs_.state.faults.commit = boot_shell_test::kEspErrNvsFailed;
    const auto passphrase = boot::parseBoardApPassphrase(
        std::string(boot::kBoardApPassphraseMinBytes, 'w'));

    const auto saved = source_.save(*passphrase);

    ASSERT_FALSE(saved.has_value());
    EXPECT_EQ(saved.error(), ApSecretError::StoreUnavailable);
}

// uses-cert: stamp GOLD 3B8B-5312-9753-AB14
TEST_F(BoardApSecretFixture, AnErasedPassphraseIsMissing)
{
    store(std::string(boot::kBoardApPassphraseMinBytes, 's'));

    ASSERT_TRUE(source_.erase().has_value());

    expectRefusal(ApSecretError::Missing);
}

// uses-cert: stamp GOLD F6B8-C438-F164-0C79
TEST_F(BoardApSecretFixture, AFailedEraseIsReported)
{
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;

    const auto erased = source_.erase();

    ASSERT_FALSE(erased.has_value());
    EXPECT_EQ(erased.error(), ApSecretError::StoreUnavailable);
}

// uses-cert: stamp GOLD 7301-225D-0E3A-E747
TEST(WipedText, LeavesOnlyZerosBehind)
{
    alignas(Buffer) std::array<char, sizeof(Buffer)> memory{};
    auto* buffer = ::new (static_cast<void*>(memory.data())) Buffer();
    std::ranges::fill(buffer->room(), 's');

    buffer->~Buffer();

    EXPECT_EQ(std::ranges::count(memory, '\0'),
              static_cast<std::ptrdiff_t>(memory.size()));
}
