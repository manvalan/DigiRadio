// uses-cert: stamp-file GOLD 728E-918C-1074-7BE7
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
// uses-cert: stamp GOLD F88E-33A1-5452-C99B
std::string textOf(std::span<const std::uint8_t> bytes)
{
    return std::string(bytes.begin(), bytes.end());
}

}  // namespace

// uses-cert: stamp GOLD E07A-D59D-DFF1-F5D2
TEST(ExchangeBodyReaderTest, ReportsTheDeclaredLength)
{
    FakeHttpExchange exchange{boot_shell_test::kStreamedBody};
    std::array<std::uint8_t, boot_shell_test::kTinyBlockBytes> storage{};
    boot_shell::ExchangeBodyReader reader{exchange, storage};

    EXPECT_EQ(reader.contentLength(),
              core::sizeOf(boot_shell_test::kStreamedBody));
}

// uses-cert: stamp GOLD 4928-54C9-DCB0-4B3C
TEST(ExchangeBodyReaderTest, ChunkIsEmptyBeforeTheFirstRead)
{
    FakeHttpExchange exchange{boot_shell_test::kStreamedBody};
    std::array<std::uint8_t, boot_shell_test::kTinyBlockBytes> storage{};
    boot_shell::ExchangeBodyReader reader{exchange, storage};

    EXPECT_TRUE(reader.chunk().empty());
    EXPECT_FALSE(reader.atEnd());
}

// uses-cert: stamp GOLD 33BC-A6EB-6B39-B268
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

// uses-cert: stamp GOLD 6CEB-DA89-B544-A717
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

// uses-cert: stamp GOLD 7419-E5E3-B7A0-E116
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
