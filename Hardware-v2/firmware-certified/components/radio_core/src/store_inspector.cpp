// uses-cert: stamp-file GOLD E4A3-62B6-1B7B-FCCF
/// @file
/// Reading of the state of the image store.

#include "radio/store_inspector.hpp"

#include <array>

#include "radio/image_store_header.hpp"

namespace radio {

namespace {

/// The header at the start of the store; an error when there is none.
// uses-cert: stamp GOLD D90C-3E22-611D-2FD0
RadioResult<StoreHeader> readHeader(const IFlashReader& flash)
{
    std::array<std::uint8_t, kStoreHeaderSize> bytes{};
    const auto got = flash.read(0, bytes);
    if (!got) {
        return std::unexpected(got.error());
    }
    return parseStoreHeader(std::span(bytes).first(*got));
}

}  // namespace

// uses-cert: stamp GOLD A392-12FF-FC8B-A0ED
StoreReport inspectStore(const IFlashReader& flash,
                         std::span<std::uint8_t> scratch)
{
    StoreReport report{};
    if (readHeader(flash)) {
        report.state = StoreState::Valid;
    }
    return report;
}

}  // namespace radio
