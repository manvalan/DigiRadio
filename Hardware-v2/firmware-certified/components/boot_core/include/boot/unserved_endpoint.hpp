// uses-cert: stamp-file GOLD B89F-0757-CFF3-77F4
/// @file
/// The endpoint of a command that this build has not composed.
#pragma once

#include "boot/endpoint.hpp"

namespace boot {

/// An endpoint that serves nothing: every request is not served. It stands
/// for a feature that is not composed.
// uses-cert: stamp GOLD 7625-2CA1-C26F-CB14
class UnservedEndpoint final : public IEndpoint {
public:
    /// Not served, whatever the request.
    [[nodiscard]] HttpResponse handle(const HttpRequest& request) override;
};

}  // namespace boot
