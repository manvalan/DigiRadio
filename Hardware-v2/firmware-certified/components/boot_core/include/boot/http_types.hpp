// uses-cert: stamp-file GOLD BE93-6C3C-6376-307D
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
// uses-cert: stamp GOLD E623-A86E-23C8-FD93
struct HttpRequest {
    /// Method the client used.
    HttpMethod method;
    /// Path of the request, without the query.
    std::string path;
    /// Text body of the request; empty for a GET.
    std::string body;
};

/// An answer of an endpoint: a status and a text body.
// uses-cert: stamp GOLD 7DB2-34C9-30CB-084F
struct HttpResponse {
    /// Status of the answer.
    HttpStatus status;
    /// Text body of the answer, JSON for the boot endpoints.
    std::string body;
};

}  // namespace boot
