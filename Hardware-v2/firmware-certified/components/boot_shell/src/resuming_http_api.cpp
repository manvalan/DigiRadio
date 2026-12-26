// uses-cert: stamp-file GOLD 414D-2F24-A668-4014
/// @file
/// Remembers how far the start of the server came.

#include "boot_shell/resuming_http_api.hpp"

#include <cstdint>
#include <expected>
#include <string_view>

#include "boot/http_types.hpp"
#include "boot_shell/esp_http_handler.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell {

// uses-cert: stamp GOLD D2F3-0571-45D5-3B06
ResumingHttpApi::ResumingHttpApi(IEspHttpApi& http) noexcept : http_(http) {}

// uses-cert: stamp GOLD 74BE-7181-65ED-01A3
void ResumingHttpApi::rewind() noexcept
{
    asked_ = 0;
}

// uses-cert: stamp GOLD 48DF-B0F1-05CA-8A2B
std::expected<void, EspCode> ResumingHttpApi::start(std::uint16_t port)
{
    if (listening_) {
        return {};
    }
    return http_.start(port).transform([this] { listening_ = true; });
}

// uses-cert: stamp GOLD 6973-6F18-4E15-1576
std::expected<void, EspCode> ResumingHttpApi::registerRoute(
    std::string_view path, boot::HttpMethod method, IEspHttpHandler& handler)
{
    ++asked_;
    if (asked_ <= registered_) {
        return {};
    }
    return http_.registerRoute(path, method, handler).transform([this] {
        ++registered_;
    });
}

// uses-cert: stamp GOLD 00A9-4BEB-D746-55B3
EspResult<std::uint16_t> ResumingHttpApi::requestStatus(
    std::uint16_t port, std::string_view path) const
{
    return http_.requestStatus(port, path);
}

}  // namespace boot_shell
