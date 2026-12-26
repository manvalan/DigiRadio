// uses-cert: stamp-file GOLD D99A-AE62-E2AF-0853
/// @file
/// Read and write of the mark.

#include "boot_shell/nvs_production_newer_mark.hpp"

#include <array>
#include <cstdint>
#include <utility>

namespace boot_shell {

namespace {

/// The mark as stored: one byte.
using StoredMark = std::array<std::uint8_t, 1>;

}  // namespace

// uses-cert: stamp GOLD 8005-30A5-75CE-C5DC
NvsProductionNewerMark::NvsProductionNewerMark(NvsBlobStore& blobs) noexcept
    : blobs_(blobs)
{
}

// uses-cert: stamp GOLD 6DF6-7C01-9297-61A4
boot::ProductionNewer NvsProductionNewerMark::read() const noexcept
{
    StoredMark stored{};
    const auto size = blobs_.read(kProductionNewerKey, stored);
    if (!size || *size != stored.size() ||
        stored.front() != std::to_underlying(boot::ProductionNewer::Yes)) {
        return boot::ProductionNewer::No;
    }
    return boot::ProductionNewer::Yes;
}

// uses-cert: stamp GOLD 7C52-90A4-7CC7-CFAA
std::expected<void, boot::MarkError> NvsProductionNewerMark::set() noexcept
{
    return write(boot::ProductionNewer::Yes);
}

// uses-cert: stamp GOLD 6226-A7E4-DF42-2A8E
std::expected<void, boot::MarkError> NvsProductionNewerMark::clear() noexcept
{
    return write(boot::ProductionNewer::No);
}

// uses-cert: stamp GOLD 54F9-44BA-B981-376C
std::expected<void, boot::MarkError> NvsProductionNewerMark::write(
    boot::ProductionNewer newer) noexcept
{
    const StoredMark stored{std::to_underlying(newer)};
    if (!blobs_.write(kProductionNewerKey, stored)) {
        return std::unexpected(boot::MarkError::WriteFailed);
    }
    return {};
}

}  // namespace boot_shell
