// uses-cert: stamp-file GOLD 9807-222C-693C-24D7
/// @file
/// The commanded format of a missing filesystem.
#pragma once

#include "api/command_gate.hpp"
#include "api/fs_control.hpp"
#include "boot/endpoint.hpp"
#include "commands/command_dispatcher.hpp"

namespace api {

/// POST /api/fs/format with {"confirm":"erase-filesystem"}: asks the port
/// for a format and answers 202; the outcome shows in the health. 400
/// invalid_json or not_confirmed, 403 refused, 409 rejected, 503
/// unavailable.
// uses-cert: stamp GOLD D6BD-3A2F-9935-E2A6
class FsFormatEndpoint final : public boot::IEndpoint {
public:
    /// Uses the parts, which must outlive the endpoint.
    // uses-cert: stamp GOLD D049-4F32-213D-E360
    FsFormatEndpoint(IFsControl& control, const ICommandGate& gate,
                     const commands::CommandDispatcher& dispatcher) noexcept
        : control_{control}, gate_{gate}, dispatcher_{dispatcher}
    {
    }

    /// Answers one request.
    [[nodiscard]] boot::HttpResponse handle(
        const boot::HttpRequest& request) override;

private:
    /// Asks the port with the token of an HTTP command.
    [[nodiscard]] boot::HttpResponse requestFormat() const;

    IFsControl& control_;
    const ICommandGate& gate_;
    const commands::CommandDispatcher& dispatcher_;
};

}  // namespace api
