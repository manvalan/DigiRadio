// uses-cert: stamp-file GOLD D6EA-A1EB-73A6-4E04
/// @file
/// Value types of the HTTP requests and answers the boot path handles.
#pragma once

#include <cstdint>
#include <string>

#include "boot/http_constants.hpp"

namespace boot {

/// Methods a request can use. The boot-path endpoints serve Get and Post
/// only and answer not-served to Put and Delete.
enum class HttpMethod { Get, Post, Put, Delete };

/// Status codes the boot-path endpoints answer with.
enum class HttpStatus : std::uint16_t {
    Ok = kHttpStatusOk,
    Accepted = kHttpStatusAccepted,
    NotModified = kHttpStatusNotModified,
    BadRequest = kHttpStatusBadRequest,
    Forbidden = kHttpStatusForbidden,
    NotFound = kHttpStatusNotFound,
    Conflict = kHttpStatusConflict,
    PayloadTooLarge = kHttpStatusPayloadTooLarge,
    TooManyRequests = kHttpStatusTooManyRequests,
    InternalError = kHttpStatusInternalError,
    ServiceUnavailable = kHttpStatusServiceUnavailable,
    UnprocessableContent = kHttpStatusUnprocessableContent,
    BadGateway = kHttpStatusBadGateway
};

/// A request as an endpoint sees it. The body is text; a firmware image is
/// streamed through IBodyReader instead.
// uses-cert: stamp GOLD 758E-BB2A-03B8-62D1
struct HttpRequest {
    /// Method the client used.
    HttpMethod method;
    /// Path of the request, without the query.
    std::string path;
    /// Text body of the request; empty for a GET.
    std::string body;
    /// Query of the request, without the "?"; empty when there is none.
    std::string query{};
};

/// An answer of an endpoint: a status and a text body.
// uses-cert: stamp GOLD D282-D1F2-7E8E-DDE0
struct HttpResponse {
    /// Status of the answer.
    HttpStatus status;
    /// Text body of the answer, JSON for the boot endpoints.
    std::string body;
};

}  // namespace boot
