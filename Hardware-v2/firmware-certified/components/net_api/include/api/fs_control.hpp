// uses-cert: stamp-file GOLD 6E5C-5757-BE6B-E628
/// @file
/// Port through which the HTTP layer asks for a format of the filesystem.
#pragma once

#include <expected>

#include "api/port_failure.hpp"
#include "platform/explicit_command.hpp"

namespace api {

/// The filesystem, as far as HTTP may change it.
// uses-cert: stamp GOLD 4CBC-A1A9-AC63-5A21
class IFsControl {
public:
    /// Lets the concrete control release its resources.
    virtual ~IFsControl() = default;

    /// Asks for a format of the missing volume, served later. Unavailable
    /// when there is nothing to format, Rejected when it may not run now.
    /// It does not block on the format.
    [[nodiscard]] virtual std::expected<void, PortFailure> requestFormat(
        const platform::ExplicitCommand& command) = 0;
};

}  // namespace api
