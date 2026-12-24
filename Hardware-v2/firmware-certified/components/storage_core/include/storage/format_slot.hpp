// uses-cert: stamp-file GOLD 0611-00C3-6CE5-643B
/// @file
/// At most one format request, handed from the asking task to the one that
/// formats.
#pragma once

#include <cstdint>
#include <expected>
#include <mutex>
#include <optional>

#include "platform/explicit_command.hpp"
#include "storage/fs_state.hpp"

namespace storage {

/// What the slot holds.
enum class FormatActivity : std::uint8_t {
    /// Nothing.
    Idle,
    /// A request that waits.
    Requested,
    /// A format that runs.
    Running,
};

/// The one format request. Safe between tasks.
// uses-cert: stamp GOLD D1FA-6821-CB65-3A0A
class FormatSlot {
public:
    /// Keeps the command, or AlreadyRunning.
    [[nodiscard]] std::expected<void, FsRequestError> put(
        const platform::ExplicitCommand& command);

    /// The command that waits, if any.
    [[nodiscard]] std::optional<platform::ExplicitCommand> waiting() const;

    /// The waiting request is now running. One task only may call it.
    void begin();

    /// The format that ran is over.
    void done();

    /// What the slot holds now.
    [[nodiscard]] FormatActivity activity() const;

private:
    mutable std::mutex lock_;
    std::optional<platform::ExplicitCommand> pending_;
    FormatActivity busy_{FormatActivity::Idle};
};

}  // namespace storage
