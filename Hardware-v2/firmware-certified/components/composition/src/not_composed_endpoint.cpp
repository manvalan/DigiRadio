// uses-cert: stamp-file GOLD 2271-E58B-C864-5CB8
/// @file
/// The answer of a route whose part this image does not compose yet.

#include "composition/not_composed_endpoint.hpp"

#include "composition/composition_constants.hpp"

namespace composition {

// uses-cert: stamp GOLD 0D42-CCFD-FBF1-DBFD
boot::HttpResponse NotComposedEndpoint::handle(
    const boot::HttpRequest& /*request*/)
{
    return boot::HttpResponse{boot::HttpStatus::ServiceUnavailable,
                              kNotComposedBody};
}

}  // namespace composition
