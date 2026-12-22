// uses-cert: stamp-file GOLD BD7E-518F-A1DD-CDF5
/// @file
/// Tests of NvsBoardApSecret: read-only access to the access point secret.
#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <new>
#include <span>
#include <string>

#include "boot/wifi_constants.hpp"
#include "boot/wifi_credentials.hpp"
#include "boot_shell/esp_constants.hpp"
#include "boot_shell/nvs_board_ap_secret.hpp"
#include "boot_shell/shell_constants.hpp"
#include "boot_shell/wiped_text.hpp"
#include "fake_esp_nvs_api.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::CredError;
using boot_shell_test::FakeEspNvsApi;
using Buffer = boot_shell::WipedText<boot_shell::kBoardApPassBufferBytes>;

/// Fixture: an NVS fake that holds the secret as the tests need.
// uses-cert: stamp GOLD 93CD-7676-A515-1AC4
class BoardApSecretFixture : public ::testing::Test {
protected:
    // uses-cert: stamp GOLD CE1C-4EDB-C467-DDCE
    void store(const std::string& value)
    {
        nvs_.state.texts[std::string(boot_shell::kBoardApNamespace) + "/" +
                         boot_shell::kBoardApPassKey] = value;
    }

    // uses-cert: stamp GOLD 077B-225A-7952-A622
    void expectRefusal(CredError reason)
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

    FakeEspNvsApi nvs_;
    boot_shell::NvsBoardApSecret source_{nvs_};
};

}  // namespace

// uses-cert: stamp GOLD F8B1-6421-7E40-97FC
TEST_F(BoardApSecretFixture, TheShortestPassphraseIsReadWhole)
{
    expectWhole(std::string(boot::kWifiPassphraseMinBytes, 's'));
}

// uses-cert: stamp GOLD CE31-19F0-31E2-E614
TEST_F(BoardApSecretFixture, TheLongestPassphraseIsReadWhole)
{
    expectWhole(std::string(boot::kWifiPassphraseMaxBytes, 'l'));
}

// uses-cert: stamp GOLD A8F0-E727-933C-7545
TEST_F(BoardApSecretFixture, AMissingKeyIsAMissingPassphrase)
{
    expectRefusal(CredError::PassphraseMissing);
}

/// A board never provisioned has no namespace: a read-only open says so.
// uses-cert: stamp GOLD 6963-ACB3-FE1D-CCF5
TEST_F(BoardApSecretFixture, AMissingNamespaceIsAMissingPassphrase)
{
    nvs_.state.faults.open = boot_shell::kEspErrNvsNotFound;

    expectRefusal(CredError::PassphraseMissing);
}

// uses-cert: stamp GOLD 6670-C97A-E33E-CA30
TEST_F(BoardApSecretFixture, AShortPassphraseIsRefused)
{
    store(std::string(boot::kWifiPassphraseMinBytes - 1, 's'));

    expectRefusal(CredError::PassphraseTooShort);
}

// uses-cert: stamp GOLD 5387-627B-1D9C-5049
TEST_F(BoardApSecretFixture, AnOverlongPassphraseIsRefused)
{
    store(std::string(boot::kWifiPassphraseMaxBytes + 1, 'l'));

    expectRefusal(CredError::PassphraseTooLong);
}

// uses-cert: stamp GOLD 4193-F191-B8E5-B107
TEST_F(BoardApSecretFixture, AnUnopenableNamespaceIsUnavailable)
{
    nvs_.state.faults.open = boot_shell_test::kEspErrNvsFailed;

    expectRefusal(CredError::StoreUnavailable);
}

// uses-cert: stamp GOLD B910-8E34-E4F3-7568
TEST_F(BoardApSecretFixture, AnUnreadableValueIsUnavailable)
{
    nvs_.state.faults.get = boot_shell_test::kEspErrNvsFailed;

    expectRefusal(CredError::StoreUnavailable);
}

// uses-cert: stamp GOLD 61F4-3E63-89E2-8818
TEST_F(BoardApSecretFixture, ReadOpensItsNamespaceReadOnlyAndClosesIt)
{
    store(std::string(boot::kWifiPassphraseMinBytes, 's'));

    static_cast<void>(source_.read());

    ASSERT_EQ(nvs_.state.openedNamespaces.size(), 1U);
    EXPECT_EQ(nvs_.state.openedNamespaces.front(),
              boot_shell::kBoardApNamespace);
    EXPECT_EQ(nvs_.state.counts.writes, 0);
    EXPECT_EQ(nvs_.state.counts.closes, 1);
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
