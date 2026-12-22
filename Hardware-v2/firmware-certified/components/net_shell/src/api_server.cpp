// uses-cert: stamp-file GOLD A643-57BC-F52A-C9C2
/// @file
/// One endpoint route per table row, registered in table order.

#include "net_shell/api_server.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <expected>
#include <utility>

#include "api/api_constants.hpp"

namespace net_shell {

namespace {

/// The endpoint of every row, in the order of api::kApiRouteTable.
using RowEndpoints = std::array<boot::IEndpoint*, api::kApiRouteCount>;

/// Puts the endpoints in the order of the table rows. The audio profile,
/// the station list and following appear twice: one row to read and one to
/// write.
// uses-cert: stamp GOLD 5495-07E3-B030-239F
RowEndpoints inRowOrder(const ApiEndpoints& endpoints)
{
    const TunerApiEndpoints& tuner = endpoints.tuner;
    const StationApiEndpoints& stations = endpoints.stations;
    const AnalogApiEndpoints& analog = endpoints.analog;
    return {&tuner.status,           &tuner.services,
            &tuner.tune,             &tuner.play,
            &tuner.seek,             &endpoints.audioProfile,
            &endpoints.audioProfile, &stations.list,
            &stations.list,          &stations.remove,
            &stations.reorder,       &stations.reset,
            &stations.tune,          &endpoints.diag,
            &analog.on,              &analog.off,
            &analog.autoOn,          &analog.autoOff,
            &endpoints.dspEeprom,    &endpoints.dspEeprom,
            &tuner.follow,           &tuner.follow};
}

/// Builds the route of each row over its endpoint.
template <std::size_t... Row>
// uses-cert: stamp GOLD 8B55-ED63-6BB3-FD59
std::array<boot_shell::EndpointRoute, api::kApiRouteCount> makeRoutes(
    const RowEndpoints& endpoints, std::index_sequence<Row...>)
{
    return {boot_shell::EndpointRoute(
        *endpoints[Row], api::kApiRouteTable[Row].method,
        api::kApiRouteTable[Row].path, api::kMaxBodyBytes)...};
}

}  // namespace

// uses-cert: stamp GOLD E7F2-6F86-A06B-B321
ApiServer::ApiServer(boot_shell::IEspHttpApi& http,
                     const ApiEndpoints& endpoints)
    : http_(http),
      routes_(makeRoutes(inRowOrder(endpoints),
                         std::make_index_sequence<api::kApiRouteCount>{}))
{
}

// uses-cert: stamp GOLD 1D23-AF8F-2815-2943
std::expected<void, boot::BootError> ApiServer::start()
{
    for (std::size_t row = 0; row < routes_.size(); ++row) {
        const api::ApiRoute& route = api::kApiRouteTable[row];
        if (!http_.registerRoute(route.path, route.method, routes_[row])) {
            return std::unexpected(boot::BootError::ListenFailed);
        }
    }
    return {};
}

// uses-cert: stamp GOLD 526D-62E5-2BAD-2DE7
bool ApiServer::isServing() const noexcept
{
    return std::ranges::any_of(routes_, &boot_shell::EndpointRoute::served);
}

}  // namespace net_shell
