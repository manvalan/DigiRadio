// uses-cert: stamp-file GOLD C9F5-FF65-5602-A406
/// @file
/// An I2S link wired to fakes, shared by the link tests.
#pragma once

#include "aio/i2s_link.hpp"
#include "fake_gpio_pin.hpp"
#include "fake_i2s_api.hpp"

namespace aio_test {

/// The link under test and everything it talks to.
// uses-cert: stamp GOLD 5463-2563-5F11-B88A
struct LinkRig {
    /// Driver fake.
    FakeI2sApi api;
    /// Scripted conditions.
    FakeI2sPreconditions conditions;
    /// Bit clock pin.
    platform_test::FakeGpioPin bclk;
    /// Word select pin.
    platform_test::FakeGpioPin ws;
    /// Data out pin.
    platform_test::FakeGpioPin dout;
    /// Data in pin.
    platform_test::FakeGpioPin din;
    /// The link under test.
    aio::I2sLink link{
        api, conditions, {bclk, ws, dout, din},
        aio::I2sLinkConfig::forBoard()};
};

}  // namespace aio_test
