// uses-cert: stamp-file GOLD 637C-3B88-4C1E-38C9
/// @file
/// How far a format has gone, and the port the volume tells it to.
#pragma once

#include <cstdint>
#include <expected>
#include <optional>

#include "core/point.hpp"
#include "core/units.hpp"
#include "platform/platform_error.hpp"

namespace storage {

/// Blocks erased by a format out of all it erases. Never more done than
/// there are blocks, and never no blocks at all.
// uses-cert: stamp GOLD EACD-1CFC-2B9B-B9DD
class FormatProgress {
public:
    /// The progress, or BadArgument when done passes total or total is 0.
    [[nodiscard]] static std::expected<FormatProgress, platform::PlatformError>
    // uses-cert: stamp GOLD 54D8-0F47-DED6-6AB1
    make(std::uint32_t done, std::uint32_t total) noexcept
    {
        if (total == 0 || done > total) {
            return std::unexpected{platform::PlatformError::BadArgument};
        }
        return FormatProgress{done, total};
    }

    /// Blocks already erased.
    // uses-cert: stamp GOLD B33B-0E23-FB8C-5C4B
    [[nodiscard]] std::uint32_t done() const noexcept { return done_; }

    /// Blocks the format erases in all.
    // uses-cert: stamp GOLD 21D3-0467-FA34-39DC
    [[nodiscard]] std::uint32_t total() const noexcept { return total_; }

    /// Same blocks of the same format.
    [[nodiscard]] bool operator==(const FormatProgress&) const = default;

private:
    // uses-cert: stamp GOLD 4BFB-658C-9012-DEAA
    FormatProgress(std::uint32_t done, std::uint32_t total) noexcept
        : done_{done}, total_{total}
    {
    }

    std::uint32_t done_;
    std::uint32_t total_;
};

/// Told after each block a format erases. It must never wait.
// uses-cert: stamp GOLD 676C-7AA1-F164-7386
class IFormatProgressSink {
public:
    /// Releases through the interface.
    virtual ~IFormatProgressSink() = default;

    /// The format reached this progress.
    virtual void reached(const FormatProgress& progress) = 0;

protected:
    /// Only implementations construct it.
    IFormatProgressSink() = default;
    IFormatProgressSink(const IFormatProgressSink&) = delete;
    IFormatProgressSink& operator=(const IFormatProgressSink&) = delete;
};

/// The format that runs: when it began on the fs task and how far it is.
// uses-cert: stamp GOLD D19F-F862-4584-B2C2
struct FormatReport {
    /// When the fs task began it; nothing while no format runs.
    std::optional<core::Instant<core::ms>> startedAt;
    /// The last block reached; nothing before the first one.
    std::optional<FormatProgress> progress;
};

}  // namespace storage
