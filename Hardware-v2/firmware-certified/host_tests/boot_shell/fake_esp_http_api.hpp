// uses-cert: stamp-file GOLD 8E1A-CFC9-B142-A2D8
/// @file
/// Fake HTTP server seam of the boot-shell tests. Routes are kept in a list;
/// a request delivered by a test reaches the handler of its route, as the
/// ESP-IDF server would send it.
#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "boot/http_types.hpp"
#include "boot_shell/esp_http_api.hpp"
#include "boot_shell/esp_http_exchange.hpp"
#include "boot_shell/esp_values.hpp"

namespace boot_shell_test {

/// Everything one fake request holds: its body, the reads and the answer.
// uses-cert: stamp GOLD C7EE-73D1-4DCF-F41A
struct ExchangeState {
    /// Body the request carries.
    std::string body;

    /// Bytes of the body already read.
    std::size_t position = 0;

    /// Bytes the last read returned.
    std::size_t bytesRead = 0;

    /// Code returned by readBody, when not the success code.
    boot_shell::EspCode readFault = boot_shell::kEspOk;

    /// Code returned by reply, when not the success code.
    boot_shell::EspCode replyFault = boot_shell::kEspOk;

    /// Status code of the answer, zero before the answer.
    std::uint16_t replyStatus = 0;

    /// Text body of the answer.
    std::string replyBody;
};

/// The calls that built an answer, in order, and the faults of its stream.
// uses-cert: stamp GOLD 501E-E442-2A39-4D98
struct StreamRecord {
    /// One entry per call, such as "type:image/png" or "chunk:ab".
    std::vector<std::string> calls;

    /// Index of the chunk whose send fails, counted from 0; none when empty.
    std::optional<std::size_t> failingChunk;

    /// Chunks sent so far.
    std::size_t chunks = 0;
};

/// One request as the fake server holds it.
// uses-cert: stamp GOLD DA69-5B98-03E4-7761
class FakeHttpExchange final : public boot_shell::IEspHttpExchange {
public:
    /// Starts a request whose body is the given text.
    explicit FakeHttpExchange(std::string body);

    /// Everything the tests set and read on this request.
    ExchangeState state;

    /// The calls that built the answer.
    StreamRecord stream;

    /// Query the request carries.
    std::string query;

    /// The query of the request.
    [[nodiscard]] std::string queryText() const override;
    /// Headers of the request, by name.
    std::map<std::string, std::string, std::less<>> headers;

    /// True when headers holds the name with this value.
    [[nodiscard]] bool headerIs(const char* name,
                                std::string_view value) const override;

    /// Records the ETag.
    [[nodiscard]] boot_shell::EspResult<void> setEntityTag(
        std::string_view value) override;

    /// Declared length of the body, as its header says.
    [[nodiscard]] std::size_t contentLength() const override;

    /// Copies the next bytes of the body into the buffer.
    [[nodiscard]] boot_shell::EspResult<void> readBody(
        std::span<std::uint8_t> buffer) override;

    /// Bytes the last read copied.
    [[nodiscard]] std::size_t bytesRead() const override;

    /// Records the answer, unless the reply fault is set.
    [[nodiscard]] boot_shell::EspResult<void> reply(
        boot::HttpStatus status, std::string_view body) override;

    /// Records the MIME type.
    [[nodiscard]] boot_shell::EspResult<void> setContentType(
        boot_shell::ContentType type) override;

    /// Records the header.
    [[nodiscard]] boot_shell::EspResult<void> setHeader(
        boot_shell::HeaderField field) override;

    /// Records the block, unless it is the failing one.
    [[nodiscard]] boot_shell::EspResult<void> sendChunk(
        std::span<const std::byte> chunk) override;

    /// Records the end of the body.
    [[nodiscard]] boot_shell::EspResult<void> endChunks() override;
};

/// Failures the fake server returns for each call.
// uses-cert: stamp GOLD 3AC4-6D95-CF80-142C
struct HttpFaults {
    /// Code returned by start.
    boot_shell::EspCode start = boot_shell::kEspOk;

    /// Code returned by registerRoute.
    boot_shell::EspCode route = boot_shell::kEspOk;

    /// Routes the server takes before it refuses the next, when set.
    std::optional<std::size_t> routeSlots{};
};

/// Everything the tests set and read on the fake HTTP seam.
// uses-cert: stamp GOLD C696-D771-6D9E-E60F
struct HttpState {
    /// Failures of the calls.
    HttpFaults faults;

    /// True once start has succeeded.
    bool listening = false;

    /// Loopback requests asked so far.
    mutable std::size_t loopbacks = 0;

    /// Calls of start so far.
    std::size_t starts = 0;

    /// Port the server listens on, after start.
    std::uint16_t port = 0;

    /// Route of every registered handler, with its path and method.
    // uses-cert: stamp GOLD 8992-9738-39B9-0D4B
    struct Route {
        /// Path the route serves.
        std::string path;

        /// Method the route accepts.
        boot::HttpMethod method;

        /// Handler that serves the requests of the route.
        boot_shell::IEspHttpHandler* handler;
    };

    /// Routes in registration order.
    std::vector<Route> routes;
};

/// HTTP server seam backed by an HttpState.
// uses-cert: stamp GOLD 160E-0927-932F-82CB
class FakeEspHttpApi final : public boot_shell::IEspHttpApi {
public:
    /// Everything the tests set and read on this fake.
    HttpState state;

    /// Starts listening; the fault, when set, is returned. A second start of
    /// a listening server fails, as the port is taken.
    [[nodiscard]] boot_shell::EspResult<void> start(
        std::uint16_t port) override;

    /// Adds the route; the fault, when set, is returned. A route the server
    /// already has is refused.
    [[nodiscard]] boot_shell::EspResult<void> registerRoute(
        std::string_view path, boot::HttpMethod method,
        boot_shell::IEspHttpHandler& handler) override;

    /// Loopback GET of the path on the port; returns the status answered.
    [[nodiscard]] boot_shell::EspResult<std::uint16_t> requestStatus(
        std::uint16_t port, std::string_view path) const override;

    /// Delivers a request to the route that matches it and returns the status
    /// it was answered with. Fails when no route matches.
    [[nodiscard]] boot_shell::EspResult<std::uint16_t> deliver(
        boot::HttpMethod method, std::string_view path,
        FakeHttpExchange& exchange) const;
};

}  // namespace boot_shell_test
