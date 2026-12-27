// uses-cert: stamp-file GOLD A2F3-7E2A-E0E1-3B94
/// @file
/// A format port of the filesystem that records the command it got.
#pragma once

#include <expected>
#include <optional>

#include "api/fs_control.hpp"

namespace api_test {

/// Port that records the command it got and answers the given result.
// uses-cert: stamp GOLD 87C9-07B7-E3B7-D65C
class FakeFsControl final : public api::IFsControl {
public:
    /// Keeps the source of the command and answers the set result.
    // uses-cert: stamp GOLD F238-278C-E64F-B5D3
    [[nodiscard]] std::expected<void, api::FsFormatRefusal> requestFormat(
        const platform::ExplicitCommand& command) override
    {
        source.emplace(command.source());
        return answer;
    }

    /// The source of the last command, none before the first.
    std::optional<platform::CommandSource> source;
    /// What the next request answers.
    std::expected<void, api::FsFormatRefusal> answer{};
};

}  // namespace api_test
