// uses-cert: stamp-file GOLD DDF1-3948-C12C-9323
/// @file
/// The endpoint that serves nothing.

#include "boot/unserved_endpoint.hpp"

#include "boot/endpoint_response.hpp"

namespace boot {

// uses-cert: stamp GOLD 7C25-5C5D-D9EF-E9BA
HttpResponse UnservedEndpoint::handle(const HttpRequest& request)
{
    static_cast<void>(request);
    return notServedResponse();
}

}  // namespace boot
