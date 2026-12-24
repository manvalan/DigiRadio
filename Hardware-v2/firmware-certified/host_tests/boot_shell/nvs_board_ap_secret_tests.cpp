// uses-cert: stamp-file GOLD 7750-99A1-75DF-D45F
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
// uses-cert: stamp GOLD 2AB7-CE0D-5A0F-1CAC
class BoardApSecretFixture : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD 6EC8-A471-FC9D-0150
    void store(const std::string& value)
    {
        nvs_.state.blobs.values[key()].assign(value.begin(), value.end());
    }

    // uses-cert: stamp GOLD F3D5-048E-AFD5-8091
    void expectRefusal(ApSecretError reason)
    {
        const auto secret = source_.read();
        ASSERT_FALSE(secret.has_value());
        EXPECT_EQ(secret.error(), reason);
    }

    // uses-cert: stamp GOLD 864A-435B-70ED-B7B5
    void expectWhole(const std::string& value)
    {
        store(value);
        const auto secret = source_.read();
        ASSERT_TRUE(secret.has_value());
        EXPECT_EQ(secret->view(), value);
    }

    // uses-cert: stamp GOLD 2F7C-7407-998C-721D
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

// uses-cert: stamp GOLD EBE6-CCC7-27C0-70BD
TEST_F(BoardApSecretFixture, TheShortestPassphraseIsReadWhole)
{
    expectWhole(std::string(boot::kBoardApPassphraseMinBytes, 's'));
}

// uses-cert: stamp GOLD 4B31-7BB8-EB29-9489
TEST_F(BoardApSecretFixture, TheLongestPassphraseIsReadWhole)
{
    expectWhole(std::string(boot::kBoardApPassphraseMaxBytes, 'l'));
}

// uses-cert: stamp GOLD 83D0-8A10-B564-2636
TEST_F(BoardApSecretFixture, AMissingKeyIsAMissingPassphrase)
{
    expectRefusal(ApSecretError::Missing);
}

/// A board never provisioned has no namespace: a read-only open says so.
// uses-cert: stamp GOLD 1399-7FAD-8CD1-2F82
TEST_F(BoardApSecretFixture, AMissingNamespaceIsAMissingPassphrase)
{
    nvs_.state.faults.open = boot_shell::kEspErrNvsNotFound;

    expectRefusal(ApSecretError::Missing);
}

// uses-cert: stamp GOLD E127-47C9-1485-631C
TEST_F(BoardApSecretFixture, AShortPassphraseIsRefused)
{
    store(std::string(boot::kBoardApPassphraseMinBytes - 1, 's'));

    expectRefusal(ApSecretError::Invalid);
}

// uses-cert: stamp GOLD 15A8-88A4-39F7-395E
TEST_F(BoardApSecretFixture, AnOverlongPassphraseIsRefused)
{
    store(std::string(boot::kBoardApPassphraseMaxBytes + 1, 'l'));

    expectRefusal(ApSecretError::Invalid);
}

// uses-cert: stamp GOLD DFAD-29C1-B43E-DBDA
TEST_F(BoardApSecretFixture, AStoredControlByteIsRefused)
{
    store(std::string(boot::kBoardApPassphraseMinBytes, 's') + "\n");

    expectRefusal(ApSecretError::Invalid);
}

/// A namespace that cannot be opened is not a board without a secret.
// uses-cert: stamp GOLD 142B-F439-59DF-D1BF
TEST_F(BoardApSecretFixture, AnUnopenableNamespaceIsUnavailable)
{
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;

    expectRefusal(ApSecretError::StoreUnavailable);
}

// uses-cert: stamp GOLD 6810-1A4A-DD0A-D7DC
TEST_F(BoardApSecretFixture, AnUnreadableValueIsUnavailable)
{
    nvs_.state.faults.get = boot_shell_test::kEspErrNvsFailed;

    expectRefusal(ApSecretError::StoreUnavailable);
}

// uses-cert: stamp GOLD AF10-7C9B-7CDC-DD00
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

// uses-cert: stamp GOLD 74EB-7692-0400-9CFE
TEST_F(BoardApSecretFixture, TheProductionMayWriteItsNamespace)
{
    EXPECT_TRUE(boot_shell::isProductionNamespace("board_ap"));
}

// uses-cert: stamp GOLD 7C21-BC33-D3B5-2D63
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

// uses-cert: stamp GOLD 75ED-FCDA-CD2D-405D
TEST_F(BoardApSecretFixture, AFailedCommitIsReported)
{
    nvs_.state.faults.commit = boot_shell_test::kEspErrNvsFailed;
    const auto passphrase = boot::parseBoardApPassphrase(
        std::string(boot::kBoardApPassphraseMinBytes, 'w'));

    const auto saved = source_.save(*passphrase);

    ASSERT_FALSE(saved.has_value());
    EXPECT_EQ(saved.error(), ApSecretError::StoreUnavailable);
}

// uses-cert: stamp GOLD 7EF1-B470-C03A-ACBB
TEST_F(BoardApSecretFixture, AnErasedPassphraseIsMissing)
{
    store(std::string(boot::kBoardApPassphraseMinBytes, 's'));

    ASSERT_TRUE(source_.erase().has_value());

    expectRefusal(ApSecretError::Missing);
}

// uses-cert: stamp GOLD B40C-FCD4-BB2C-2B49
TEST_F(BoardApSecretFixture, AFailedEraseIsReported)
{
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;

    const auto erased = source_.erase();

    ASSERT_FALSE(erased.has_value());
    EXPECT_EQ(erased.error(), ApSecretError::StoreUnavailable);
}

// uses-cert: stamp GOLD 3351-9D76-2752-9150
TEST(WipedText, LeavesOnlyZerosBehind)
{
    alignas(Buffer) std::array<char, sizeof(Buffer)> memory{};
    auto* buffer = ::new (static_cast<void*>(memory.data())) Buffer();
    std::ranges::fill(buffer->room(), 's');

    buffer->~Buffer();

    EXPECT_EQ(std::ranges::count(memory, '\0'),
              static_cast<std::ptrdiff_t>(memory.size()));
}
