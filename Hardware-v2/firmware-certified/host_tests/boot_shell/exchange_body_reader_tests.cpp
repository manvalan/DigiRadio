// uses-cert: stamp-file GOLD 4C3D-4FD3-05B2-C4F7
/// @file
/// Tests of ExchangeBodyReader: a request body streamed in blocks.
#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>

#include "core/text_size.hpp"
#include "boot/boot_error.hpp"
#include "boot_shell/exchange_body_reader.hpp"
#include "fake_esp_http_api.hpp"
#include "shell_test_constants.hpp"

namespace {

using boot::BootError;
using boot_shell_test::FakeHttpExchange;

/// Text that a block holds, read back from the bytes of the chunk.
// uses-cert: stamp GOLD EAC3-3C51-74EA-FE1D
std::string textOf(std::span<const std::uint8_t> bytes)
{
    return std::string(bytes.begin(), bytes.end());
}

}  // namespace

// uses-cert: stamp GOLD A4B0-D62C-2FAC-A05B
TEST(ExchangeBodyReaderTest, ReportsTheDeclaredLength)
{
    FakeHttpExchange exchange{boot_shell_test::kStreamedBody};
    std::array<std::uint8_t, boot_shell_test::kTinyBlockBytes> storage{};
    boot_shell::ExchangeBodyReader reader{exchange, storage};

    EXPECT_EQ(reader.contentLength(),
              core::sizeOf(boot_shell_test::kStreamedBody));
}

// uses-cert: stamp GOLD EFA7-C83D-F954-4924
TEST(ExchangeBodyReaderTest, ChunkIsEmptyBeforeTheFirstRead)
{
    FakeHttpExchange exchange{boot_shell_test::kStreamedBody};
    std::array<std::uint8_t, boot_shell_test::kTinyBlockBytes> storage{};
    boot_shell::ExchangeBodyReader reader{exchange, storage};

    EXPECT_TRUE(reader.chunk().empty());
    EXPECT_FALSE(reader.atEnd());
}

// uses-cert: stamp GOLD 97C9-3A5E-2E31-2A50
TEST(ExchangeBodyReaderTest, StreamsTheBodyInBlocksUntilTheEnd)
{
    FakeHttpExchange exchange{boot_shell_test::kStreamedBody};
    std::array<std::uint8_t, boot_shell_test::kTinyBlockBytes> storage{};
    boot_shell::ExchangeBodyReader reader{exchange, storage};
    std::string received;

    while (!reader.atEnd()) {
        ASSERT_TRUE(reader.readChunk().has_value());
        received += textOf(reader.chunk());
    }

    EXPECT_EQ(received, boot_shell_test::kStreamedBody);
}

// uses-cert: stamp GOLD 503B-227B-C44B-4299
TEST(ExchangeBodyReaderTest, LastBlockHoldsOnlyTheRemainingBytes)
{
    FakeHttpExchange exchange{boot_shell_test::kStreamedBody};
    std::array<std::uint8_t, boot_shell_test::kTinyBlockBytes> storage{};
    boot_shell::ExchangeBodyReader reader{exchange, storage};

    for (std::size_t block = 0; block < 2; ++block) {
        ASSERT_TRUE(reader.readChunk().has_value());
    }
    ASSERT_TRUE(reader.readChunk().has_value());

    EXPECT_EQ(textOf(reader.chunk()), "e");
    EXPECT_TRUE(reader.atEnd());
}

// uses-cert: stamp GOLD 45EB-B647-22A0-0C73
TEST(ExchangeBodyReaderTest, FailedReadIsBodyReadFailed)
{
    FakeHttpExchange exchange{boot_shell_test::kStreamedBody};
    exchange.state.readFault = boot_shell_test::kEspErrFlashFailed;
    std::array<std::uint8_t, boot_shell_test::kTinyBlockBytes> storage{};
    boot_shell::ExchangeBodyReader reader{exchange, storage};

    const auto result = reader.readChunk();

    ASSERT_FALSE(result.has_value());
    EXPECT_EQ(result.error(), BootError::BodyReadFailed);
}
