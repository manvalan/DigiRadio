// uses-cert: stamp-file GOLD C2D6-E12B-DDFF-2464
/// @file
/// The endpoint that serves nothing.

#include "boot/unserved_endpoint.hpp"

#include "boot/endpoint_response.hpp"

namespace boot {

// uses-cert: stamp GOLD 88F4-51E7-A6B4-5BE9
HttpResponse UnservedEndpoint::handle(const HttpRequest& request)
{
    static_cast<void>(request);
    return notServedResponse();
}

}  // namespace boot
