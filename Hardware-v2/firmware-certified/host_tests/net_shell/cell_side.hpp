// uses-cert: stamp-file GOLD 5284-52BE-BDBF-7CDD
/// @file
/// The real cell endpoint, for the tests of the server.
#pragma once

#include "api/cell_endpoint.hpp"
#include "fake_cell_port.hpp"

namespace net_shell_test {

/// The real cell endpoint over its fake port.
// uses-cert: stamp GOLD 670C-DE2C-A4BD-EE39
struct CellSide {
    // uses-cert: stamp GOLD 1DD0-D462-DBC6-F91E
    explicit CellSide(const api::ICommandGate& gate) : endpoint(port, gate) {}

    api_test::FakeCells port;
    api::CellEndpoint endpoint;
};

}  // namespace net_shell_test
