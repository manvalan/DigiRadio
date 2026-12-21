// uses-cert: stamp-file GOLD D1A6-1D9A-1AD5-4419
/// @file
/// An I2S link wired to fakes, shared by the link tests.
#pragma once

#include "aio/i2s_link.hpp"
#include "fake_gpio_pin.hpp"
#include "fake_i2s_api.hpp"

namespace aio_test {

/// The link under test and everything it talks to.
// uses-cert: stamp GOLD 3FCB-CB68-3653-DD25
struct LinkRig {
    FakeI2sApi api;
    FakeI2sPreconditions conditions;
    platform_test::FakeGpioPin bclk;
    platform_test::FakeGpioPin ws;
    platform_test::FakeGpioPin dout;
    platform_test::FakeGpioPin din;
    aio::I2sLink link{
        api, conditions, {bclk, ws, dout, din},
        aio::I2sLinkConfig::forBoard()};
};

}  // namespace aio_test
