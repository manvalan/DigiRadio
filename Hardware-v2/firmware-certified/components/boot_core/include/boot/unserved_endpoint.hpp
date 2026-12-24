// uses-cert: stamp-file GOLD C68D-CA08-0553-5FAB
/// @file
/// The endpoint of a command that this build has not composed.
#pragma once

#include "boot/endpoint.hpp"

namespace boot {

/// An endpoint that serves nothing: every request is not served. It stands
/// for a feature that is not composed.
// uses-cert: stamp GOLD 0869-CBBC-4E56-CA7D
class UnservedEndpoint final : public IEndpoint {
public:
    /// Not served, whatever the request.
    [[nodiscard]] HttpResponse handle(const HttpRequest& request) override;
};

}  // namespace boot
