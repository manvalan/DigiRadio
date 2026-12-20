/**
 * @file    SetupWebServer.cpp
 * @brief   SetupWebServer implementation.
 *
 * DigiRadio firmware — https://github.com/manvalan/DigiRadio
 *
 * Copyright 2026 Michele Bigi
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * @author  Michele Bigi
 * @date    2026-07-06
 */

#include "net/SetupWebServer.hpp"

#include "sdkconfig.h"

#include "core/AudioProfile.hpp"
#include "core/AudioProfileJson.hpp"
#include "core/BluetoothJson.hpp"
#include "core/Bt1035ScannedDevice.hpp"
#include "core/CompanionChipStatus.hpp"
#include "core/DspProgramBlob.hpp"
#include "core/IntegrationError.hpp"
#include "core/ParseError.hpp"
#include "core/PowerStateJson.hpp"
#include "core/AfFollowJson.hpp"
#include "core/SignalQuality.hpp"
#include "core/SeekDirection.hpp"
#include "core/StationListJson.hpp"
#include "core/StoreError.hpp"
#include "core/TunerJson.hpp"
#include "core/DspParamJson.hpp"
#include "core/WifiProvisionJson.hpp"
#include "core/WifiScanJson.hpp"
#include "net/WifiScanner.hpp"
#include "tuner/SpectrumScanService.hpp"
#include "tuner/TunerService.hpp"
#include "audio/AudioService.hpp"
#include "audio/PresetService.hpp"
#include "core/AudioPresetJson.hpp"
#include "bluetooth/BluetoothService.hpp"
#include "station/StationService.hpp"
#include "integration/IntegrationService.hpp"
#if !CONFIG_IDF_TARGET_ESP32S31
#include "adau1701/FlashDspProgramSource.hpp"
#include "adau1701/Adau1701ParamTable.hpp"
#endif
#include "ota/OtaService.hpp"
#include "ota/OtaError.hpp"
#include "core/OtaAppDescriptor.hpp"
#include "core/WebRadioJson.hpp"
#include "bt1035/Bt1035Error.hpp"
#include "webradio/WebRadioService.hpp"

#include "esp_http_server.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include <array>
#include <cstring>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace net {

namespace {

SystemDiagnosticsProvider gSystemDiagnostics = nullptr;
SystemDiagnosticsProvider gFullDiagnostics = nullptr;
SafeRestartRequest gSafeRestart = nullptr;
const DspStoreApi* gDspStore = nullptr;
const DspFeaturesApi* gDspFeatures = nullptr;
const AlarmApi* gAlarmApi = nullptr;
tuner::SpectrumScanService* gSpectrum = nullptr;
const SlideApi* gSlideApi = nullptr;
audio::PresetService* gPresets = nullptr;
constexpr char kTag[] = "SetupWebServer";
constexpr char kFirmwareVersion[] = "0.13.0";
constexpr unsigned kRebootDelaySec = 3;

extern const uint8_t index_html_gz_start[] asm(
    "_binary_index_html_gz_start");
extern const uint8_t index_html_gz_end[] asm(
    "_binary_index_html_gz_end");

/**
 * @brief    routeContextStorage — app-lifetime HTTP handler dependencies.
 *
 * @dname    routeContextStorage
 * @return   Reference to the singleton route context.
 * @pubstate Populated in SetupWebServer::start(); stable across moves so
 *           esp_http_server user_ctx never goes stale.
 *
 * @author   Michele Bigi
 * @date     2026-08-05
 */
[[nodiscard]] HttpRouteContext& routeContextStorage() noexcept
{
    static HttpRouteContext ctx{
        .store = nullptr,
        .tuner = nullptr,
        .audio = nullptr,
        .bluetooth = nullptr,
        .stations = nullptr,
        .integration = nullptr,
        .ota = nullptr,
        .webRadio = nullptr,
        .phoneStream = nullptr,
        .antennaCalibration = nullptr,
        .companionChips = {},
        .deviceIdentity = core::DeviceIdentity::unknown(),
    };
    return ctx;
}

/**
 * @brief    routeContextReady — whether start() populated route dependencies.
 *
 * @dname    routeContextReady
 * @return   true after SetupWebServer::start() succeeds.
 * @pubstate reads routeContextStorage().store.
 *
 * @author   Michele Bigi
 * @date     2026-08-05
 */
[[nodiscard]] bool routeContextReady() noexcept
{
    return routeContextStorage().store != nullptr;
}

/**
 * @brief    routeContextFrom — read handler dependencies from user_ctx.
 *
 * @dname    routeContextFrom
 * @param    req  HTTP request handle from esp_http_server.
 * @return   Route context pointer, or nullptr when unset.
 * @pubstate none
 *
 * @author   Michele Bigi
 * @date     2026-07-06
 */
[[nodiscard]] HttpRouteContext* routeContextFrom(httpd_req_t* req) noexcept
{
    if (req != nullptr && req->user_ctx != nullptr) {
        return static_cast<HttpRouteContext*>(req->user_ctx);
    }
    return routeContextReady() ? &routeContextStorage() : nullptr;
}

/**
 * @brief    rebootTask — restart after provisioning so STA mode can run.
 *
 * @dname    rebootTask
 * @param    arg  Unused.
 * @pubstate calls esp_restart.
 *
 * @author   Michele Bigi
 * @date     2026-07-06
 */
void rebootTask(void* arg)
{
    (void)arg;
    vTaskDelay(pdMS_TO_TICKS(kRebootDelaySec * 1000));
    esp_restart();
}

/**
 * @brief    parseErrorToken — map ParseError to a safe API reason string.
 *
 * @dname    parseErrorToken
 * @param    error  Parse failure from the pure core.
 * @return   Short reason token without secrets.
 * @pubstate none
 *
 * @author   Michele Bigi
 * @date     2026-07-06
 */
[[nodiscard]] const char* parseErrorToken(core::ParseError error) noexcept
{
    switch (error) {
    case core::ParseError::InvalidJson:
        return "invalid_json";
    case core::ParseError::MissingField:
        return "missing_field";
    case core::ParseError::InvalidSsid:
        return "invalid_ssid";
    case core::ParseError::InvalidPassword:
        return "invalid_password";
    }
    return "parse_error";
}

[[nodiscard]] const char* tunerErrorToken(core::TunerError error) noexcept
{
    switch (error) {
    case core::TunerError::NotBooted:
        return "not_booted";
    case core::TunerError::WrongBand:
        return "wrong_band";
    case core::TunerError::TuneFailed:
        return "tune_failed";
    case core::TunerError::ServiceListEmpty:
        return "service_list_empty";
    case core::TunerError::InvalidInput:
        return "invalid_input";
    case core::TunerError::HardwareFailed:
        return "hardware_failed";
    }
    return "tuner_error";
}

[[nodiscard]] const char* integrationErrorToken(
    core::IntegrationError error) noexcept
{
    switch (error) {
    case core::IntegrationError::StoreFailed:
        return "store_failed";
    case core::IntegrationError::PresetNotFound:
        return "not_found";
    case core::IntegrationError::TuneFailed:
        return "tune_failed";
    case core::IntegrationError::AudioFailed:
        return "audio_failed";
    }
    return "integration_error";
}

[[nodiscard]] const char* bt1035ErrorToken(bt1035::Bt1035Error error) noexcept
{
    switch (error) {
    case bt1035::Bt1035Error::NotBooted:
        return "not_booted";
    case bt1035::Bt1035Error::AtTimeout:
        return "at_timeout";
    case bt1035::Bt1035Error::AtError:
        return "at_error";
    case bt1035::Bt1035Error::UnexpectedResponse:
        return "unexpected_response";
    case bt1035::Bt1035Error::ResetFailed:
    case bt1035::Bt1035Error::UartInitFailed:
        return "driver_failed";
    }
    return "bluetooth_error";
}

template <std::size_t N>
[[nodiscard]] bool readRequestBodyImpl(httpd_req_t* req, std::array<char, N>& body)
{
    int received = 0;
    while (received < static_cast<int>(body.size()) - 1) {
        const int chunk = httpd_req_recv(req, body.data() + received,
                                         body.size() - 1 - received);
        if (chunk <= 0) {
            break;
        }
        received += chunk;
    }
    body[static_cast<std::size_t>(received)] = '\0';
    return received > 0;
}

template <std::size_t N>
[[nodiscard]] bool readRequestBody(httpd_req_t* req, std::array<char, N>& body)
{
    return readRequestBodyImpl(req, body);
}

/**
 * @brief    diagGetHandler — serve GET /api/diag as JSON.
 *
 * @dname    diagGetHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate calls the board's full diagnostics provider.
 *
 * @author   Michele Bigi
 * @date     2026-12-20
 */
esp_err_t diagGetHandler(httpd_req_t* req)
{
    if (gFullDiagnostics == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_sendstr(req, "{\"error\":\"no diagnostics on this board\"}");
    }
    const std::string body = gFullDiagnostics();
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, body.data(), static_cast<ssize_t>(body.size()));
}

/**
 * @brief    safeRestartPostHandler — POST /api/system/safe: boot the safe image.
 *
 * Boards that keep a known-good image in the other OTA slot register a
 * request function; it selects that slot and restarts shortly after this
 * reply. Without one, or without a safe image, the route answers 409/503.
 */
esp_err_t safeRestartPostHandler(httpd_req_t* req)
{
    httpd_resp_set_type(req, "application/json");
    if (gSafeRestart == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_sendstr(req, "{\"error\":\"not supported on this board\"}");
    }
    if (!gSafeRestart()) {
        httpd_resp_set_status(req, "409 Conflict");
        return httpd_resp_sendstr(req, "{\"error\":\"no safe image in the other slot\"}");
    }
    return httpd_resp_sendstr(req, "{\"status\":\"restarting into the safe image\"}");
}

/**
 * @brief    healthGetHandler — serve GET /api/health as JSON.
 *
 * @dname    healthGetHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate none; serialises HealthStatus via the pure core.
 *
 * @author   Michele Bigi
 * @date     2026-07-06
 */
esp_err_t healthGetHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);

    bool si4684Ready = false;
    bool adau1701Ready = false;
    bool bt1035Ready = false;
    const char* serialNumber = "unknown";
    if (ctx != nullptr) {
        si4684Ready = ctx->companionChips.si4684Ready;
        adau1701Ready = ctx->companionChips.adau1701Ready;
        // Live state, not the one-time boot snapshot in companionChips:
        // BT1035 boot can fail at power-on and succeed later via the
        // background retry (see hw_boot's bt1035RetryTask), and the module
        // can be turned back off/on at runtime via /api/bluetooth/disable
        // and /api/bluetooth/enable — same source BluetoothService::
        // isEnabled() that GET /api/bluetooth/status reports as "booted".
        bt1035Ready = ctx->bluetooth != nullptr
                          ? ctx->bluetooth->isEnabled()
                          : ctx->companionChips.bt1035Ready;
        const std::string_view serial = ctx->deviceIdentity.serialNumber();
        if (!serial.empty() && serial.size() <= 32U) {
            serialNumber = serial.data();
        }
    }

    char ipAddr[16] = {};
    esp_netif_t* staNetif = esp_netif_get_handle_from_ifkey("WIFI_STA_DEF");
    if (staNetif != nullptr) {
        esp_netif_ip_info_t ipInfo{};
        if (esp_netif_get_ip_info(staNetif, &ipInfo) == ESP_OK
            && ipInfo.ip.addr != 0U) {
            std::snprintf(ipAddr, sizeof(ipAddr), IPSTR, IP2STR(&ipInfo.ip));
        }
    }
    if (ipAddr[0] == '\0') {
        esp_netif_t* apNetif = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
        if (apNetif != nullptr) {
            esp_netif_ip_info_t ipInfo{};
            if (esp_netif_get_ip_info(apNetif, &ipInfo) == ESP_OK
                && ipInfo.ip.addr != 0U) {
                std::snprintf(ipAddr, sizeof(ipAddr), IPSTR, IP2STR(&ipInfo.ip));
            }
        }
    }

    char json[320];
    int jsonLen = 0;
    if (ipAddr[0] != '\0') {
        jsonLen = std::snprintf(
            json, sizeof(json),
            R"({"status":"ok","fw":"%s","serialNumber":"%s","ip":"%s","chips":{"si4684":%s,"adau1701":%s,"bt1035":%s}})",
            kFirmwareVersion, serialNumber, ipAddr,
            si4684Ready ? "true" : "false", adau1701Ready ? "true" : "false",
            bt1035Ready ? "true" : "false");
    } else {
        jsonLen = std::snprintf(
            json, sizeof(json),
            R"({"status":"ok","fw":"%s","serialNumber":"%s","chips":{"si4684":%s,"adau1701":%s,"bt1035":%s}})",
            kFirmwareVersion, serialNumber, si4684Ready ? "true" : "false",
            adau1701Ready ? "true" : "false", bt1035Ready ? "true" : "false");
    }
    if (jsonLen <= 0 || jsonLen >= static_cast<int>(sizeof(json))) {
        httpd_resp_set_status(req, "500 Internal Server Error");
        return httpd_resp_send(req, nullptr, 0);
    }

    std::string body(json, static_cast<std::size_t>(jsonLen));
    if (gSystemDiagnostics != nullptr) {
        body.pop_back(); // reopen the top-level object
        body += R"(,"system":)" + gSystemDiagnostics() + "}";
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, body.c_str(), body.size());
}

/**
 * @brief    tunerStatusGetHandler — serve GET /api/tuner/status as JSON.
 *
 * @dname    tunerStatusGetHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate uses route context tuner service.
 *
 * @author   Michele Bigi
 * @date     2026-07-06
 */
esp_err_t tunerStatusGetHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->tuner == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }
    auto status = ctx->tuner->refreshStatus();
    if (!status) {
        const std::string json =
            core::serializeTunerErrorJson(tunerErrorToken(status.error()));
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }
    if (gSlideApi != nullptr && status->band == core::TunerBand::Dab) {
        gSlideApi->touch();
        if (const auto slide = gSlideApi->current(); slide) {
            status->dabSlideId = slide->id;
        }
    }
    const std::string json = core::serializeTunerStatusJson(*status);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    tunerSignalGetHandler — serve GET /api/tuner/signal as JSON.
 *
 * @dname    tunerSignalGetHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate reads a fresh tuner snapshot; core::computeSignalQuality().
 *
 * @author   Michele Bigi
 * @date     2026-10-21
 */
esp_err_t tunerSignalGetHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->tuner == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }
    auto status = ctx->tuner->refreshStatus();
    if (!status) {
        const std::string json =
            core::serializeTunerErrorJson(tunerErrorToken(status.error()));
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }
    const std::string json =
        core::serializeSignalQualityJson(core::computeSignalQuality(*status));
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    tunerServicesGetHandler — serve GET /api/tuner/services as JSON.
 *
 * @dname    tunerServicesGetHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate uses route context tuner service.
 *
 * @author   Michele Bigi
 * @date     2026-07-06
 */
esp_err_t tunerServicesGetHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->tuner == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }
    auto services = ctx->tuner->listDabServices();
    if (!services) {
        const std::string json =
            core::serializeTunerErrorJson(tunerErrorToken(services.error()));
        httpd_resp_set_status(req, "409 Conflict");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }
    const std::string json = core::serializeTunerServicesJson(*services);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    tunerTunePostHandler — accept POST /api/tuner/tune JSON.
 *
 * @dname    tunerTunePostHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate uses route context tuner service.
 *
 * @author   Michele Bigi
 * @date     2026-07-06
 */
esp_err_t tunerTunePostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->tuner == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    std::array<char, 512> body{};
    if (!readRequestBody(req, body)) {
        httpd_resp_set_status(req, "400 Bad Request");
        return httpd_resp_send(req, nullptr, 0);
    }

    const auto parsed =
        core::parseTunerTuneJson(std::string_view(body.data()));
    if (!parsed) {
        const std::string json = core::serializeTunerErrorJson("invalid_json");
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    std::expected<void, core::TunerError> result = std::unexpected(
        core::TunerError::InvalidInput);
    // Omitting antcap uses the board's saved calibration for that band (or
    // hardware auto-tune if never calibrated) — only an explicit value in
    // the request overrides it, e.g. for a calibration sweep.
    if (parsed->band == core::TunerBand::Dab) {
        result = ctx->tuner->tuneDab(parsed->dabFreqIndex, parsed->antCap);
    } else if (parsed->fmFrequency) {
        result = ctx->tuner->tuneFm(*parsed->fmFrequency, parsed->antCap);
    }

    if (!result) {
        const std::string json =
            core::serializeTunerErrorJson(tunerErrorToken(result.error()));
        httpd_resp_set_status(req, "409 Conflict");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    auto status = ctx->tuner->refreshStatus();
    const std::string json = status
        ? core::serializeTunerStatusJson(*status)
        : std::string("{\"status\":\"ok\"}");
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    tunerPlayPostHandler — accept POST /api/tuner/play JSON.
 *
 * @dname    tunerPlayPostHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate uses route context tuner service.
 *
 * @author   Michele Bigi
 * @date     2026-07-06
 */
esp_err_t tunerPlayPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->tuner == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    std::array<char, 512> body{};
    if (!readRequestBody(req, body)) {
        httpd_resp_set_status(req, "400 Bad Request");
        return httpd_resp_send(req, nullptr, 0);
    }

    const auto parsed =
        core::parseTunerPlayJson(std::string_view(body.data()));
    if (!parsed) {
        const std::string json = core::serializeTunerErrorJson("invalid_json");
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    if (auto play = ctx->tuner->playDabService(parsed->serviceId,
                                               parsed->componentId);
        !play) {
        const std::string json =
            core::serializeTunerErrorJson(tunerErrorToken(play.error()));
        httpd_resp_set_status(req, "409 Conflict");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"status\":\"playing\"}", 20);
}

/**
 * @brief    tunerSeekPostHandler — accept POST /api/tuner/seek (FM up/down).
 *
 * @dname    tunerSeekPostHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate uses route context tuner service with parsed SeekDirection.
 *
 * @author   Michele Bigi
 * @date     2026-07-06
 */
esp_err_t tunerSeekPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->tuner == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    std::array<char, 128> body{};
    (void)readRequestBody(req, body);
    const auto direction = core::parseTunerSeekJson(std::string_view(body.data()));
    if (!direction) {
        const std::string json =
            core::serializeTunerErrorJson(parseErrorToken(direction.error()));
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    auto freq = ctx->tuner->seekFm(*direction);
    if (freq) {
        const std::string json = std::string("{\"frequency_khz\":")
            + std::to_string(freq->value()) + "}";
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    const std::string json =
        core::serializeTunerErrorJson(tunerErrorToken(freq.error()));
    httpd_resp_set_status(req, "409 Conflict");
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    tunerScanPostHandler — automatic FM/DAB station search (test mode).
 *
 * @dname    tunerScanPostHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate uses route context tuner service; may block tens of seconds.
 *
 * @author   Michele Bigi
 * @date     2026-08-05
 */
esp_err_t tunerScanPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->tuner == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    std::array<char, 512> body{};
    if (!readRequestBody(req, body)) {
        httpd_resp_set_status(req, "400 Bad Request");
        return httpd_resp_send(req, nullptr, 0);
    }

    const auto parsed =
        core::parseTunerScanJson(std::string_view(body.data()));
    if (!parsed) {
        const std::string json =
            core::serializeTunerErrorJson(parseErrorToken(parsed.error()));
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    ESP_LOGI(kTag, "tuner scan HTTP band=%s max_steps=%u name='%.*s'",
             parsed->band == core::TunerBand::Fm ? "fm" : "dab",
             static_cast<unsigned>(parsed->maxSteps),
             static_cast<int>(parsed->nameFilter.size()),
             parsed->nameFilter.c_str());

    auto result = ctx->tuner->scanForStation(*parsed);
    if (!result) {
        const std::string json =
            core::serializeTunerErrorJson(tunerErrorToken(result.error()));
        httpd_resp_set_status(req, "409 Conflict");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    const std::string json = core::serializeTunerScanJson(*result);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    tunerFullScanPostHandler — full FM band sweep for a channel list.
 *
 * @dname    tunerFullScanPostHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate uses route context tuner service; blocks for the whole sweep
 *           (tens of seconds); does not persist to the station store.
 *
 * @author   Michele Bigi
 * @date     2026-08-18
 */
esp_err_t tunerFullScanPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->tuner == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    ESP_LOGI(kTag, "tuner full FM band scan HTTP request");

    auto result = ctx->tuner->scanFullFmBand();
    if (!result) {
        const std::string json =
            core::serializeTunerErrorJson(tunerErrorToken(result.error()));
        httpd_resp_set_status(req, "409 Conflict");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    const std::string json = core::serializeTunerFmBandScanJson(*result);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    tunerCalibrateAntennaPostHandler — save the FM ANTCAP found by
 *           a calibration sweep as the board's permanent default.
 *
 * @dname    tunerCalibrateAntennaPostHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate writes the 24AA025E48 via route context antenna calibration
 *           bridge, then updates the live tuner default immediately.
 *
 * @author   Michele Bigi
 * @date     2026-08-19
 */
esp_err_t tunerCalibrateAntennaPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->tuner == nullptr
        || ctx->antennaCalibration == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    std::array<char, 128> body{};
    if (!readRequestBody(req, body)) {
        httpd_resp_set_status(req, "400 Bad Request");
        return httpd_resp_send(req, nullptr, 0);
    }

    const auto parsed =
        core::parseAntennaCalibrationJson(std::string_view(body.data()));
    if (!parsed) {
        const std::string json = core::serializeTunerErrorJson("invalid_json");
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    const bool isDab = parsed->band == core::TunerBand::Dab;
    const bool saved = isDab ? ctx->antennaCalibration->saveDab(parsed->antCap)
                              : ctx->antennaCalibration->save(parsed->antCap);
    if (!saved) {
        const std::string json = core::serializeTunerErrorJson("store_failed");
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }
    if (isDab) {
        ctx->tuner->setDefaultDabAntCap(parsed->antCap);
    } else {
        ctx->tuner->setDefaultFmAntCap(parsed->antCap);
    }

    const std::string json =
        std::string("{\"status\":\"saved\",\"band\":\"")
        + (isDab ? "dab" : "fm") + "\",\"antcap\":"
        + std::to_string(parsed->antCap) + "}";
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    tunerXtalCalibratePostHandler — POST /api/tuner/xtal-calibrate.
 *
 * Diagnostic-only, 2026-08-23: reboots the Si4684 with new IBIAS/CTUN/
 * XTAL_FREQ (AN649 §Command 0x01 POWER_UP) without an ESP32 restart or
 * NVS persistence, so a calibration script can iterate crystal parameters
 * live. Caller must re-tune afterwards -- this only reboots the chip.
 * See FM_RSQ_STATUS FREQOFF (GET /api/tuner/status, "freqoff_ppm") for the
 * measurement this is meant to null out.
 */
esp_err_t tunerXtalCalibratePostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->antennaCalibration == nullptr
        || ctx->antennaCalibration->recalibrateXtal == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    std::array<char, 128> body{};
    if (!readRequestBody(req, body)) {
        httpd_resp_set_status(req, "400 Bad Request");
        return httpd_resp_send(req, nullptr, 0);
    }

    const auto parsed =
        core::parseXtalCalibrationJson(std::string_view(body.data()));
    if (!parsed) {
        const std::string json = core::serializeTunerErrorJson("invalid_json");
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    if (!ctx->antennaCalibration->recalibrateXtal(
            parsed->ibias, parsed->ctun, parsed->xtalFreqHz)) {
        const std::string json = core::serializeTunerErrorJson("boot_failed");
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    // Persist every successful live recalibration (2026-08-24): each board
    // may need its own crystal trim, so the value found by a calibration
    // sweep must survive a reboot, not just last until the next power
    // cycle. The live apply above already succeeded regardless of whether
    // this write does -- report it separately rather than failing the
    // whole request on an EEPROM hiccup.
    bool persisted = false;
    if (ctx->antennaCalibration->saveXtal != nullptr) {
        persisted = ctx->antennaCalibration->saveXtal(
            parsed->ibias, parsed->ctun, parsed->xtalFreqHz);
    }

    const std::string json =
        std::string("{\"status\":\"recalibrated\",\"ibias\":")
        + std::to_string(parsed->ibias) + ",\"ctun\":"
        + std::to_string(parsed->ctun) + ",\"xtal_freq_hz\":"
        + std::to_string(parsed->xtalFreqHz) + ",\"persisted\":"
        + (persisted ? "true" : "false") + "}";
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    audioProfileGetHandler — serve GET /api/audio/profile JSON.
 *
 * @dname    audioProfileGetHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate reads route context audio service snapshot.
 *
 * @author   Michele Bigi
 * @date     2026-07-06
 */
esp_err_t audioProfileGetHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->audio == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }
    const std::string json =
        core::serializeAudioProfileJson(ctx->audio->currentProfile());
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    audioProfilePutHandler — accept PUT /api/audio/profile JSON.
 *
 * @dname    audioProfilePutHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate parses profile, safeloads ADAU1701, persists to NVS.
 *
 * @author   Michele Bigi
 * @date     2026-07-06
 */
esp_err_t audioProfilePutHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->audio == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    std::array<char, 2048> body{};
    if (!readRequestBody(req, body)) {
        httpd_resp_set_status(req, "400 Bad Request");
        return httpd_resp_send(req, nullptr, 0);
    }

    const auto parsed =
        core::parseAudioProfileJson(std::string_view(body.data()));
    if (!parsed) {
        const std::string json =
            core::serializeAudioErrorJson(parseErrorToken(parsed.error()));
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    if (auto applied = ctx->audio->applyProfile(*parsed, true); !applied) {
        const std::string json = core::serializeAudioErrorJson("store_failed");
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    const std::string json = core::serializeAudioSavedJson();
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    audioResetPostHandler — restore factory-flat profile.
 *
 * @dname    audioResetPostHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate applies AudioProfile::factoryDefault() and persists to NVS.
 *
 * @author   Michele Bigi
 * @date     2026-07-06
 */
esp_err_t audioResetPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->audio == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    const core::AudioProfile defaults = core::AudioProfile::factoryDefault();
    if (auto applied = ctx->audio->applyProfile(defaults, true); !applied) {
        const std::string json = core::serializeAudioErrorJson("store_failed");
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    const std::string json = core::serializeAudioSavedJson();
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    audioEnhancePostHandler — apply stereo or bass enhancement level.
 *
 * @dname    audioEnhancePostHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate parses level, updates AudioService, persists to NVS.
 *
 * @author   Michele Bigi
 * @date     2026-07-06
 */
esp_err_t audioEnhancePostHandler(httpd_req_t* req, bool stereo)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->audio == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    std::array<char, 512> body{};
    if (!readRequestBody(req, body)) {
        httpd_resp_set_status(req, "400 Bad Request");
        return httpd_resp_send(req, nullptr, 0);
    }

    const auto parsed = core::parseEnhanceLevelJson(std::string_view(body.data()));
    if (!parsed) {
        const std::string json =
            core::serializeAudioErrorJson(parseErrorToken(parsed.error()));
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    const std::expected<void, core::StoreError> applied = stereo
        ? ctx->audio->setStereoEnhance(*parsed, true)
        : ctx->audio->setBassEnhance(*parsed, true);
    if (!applied) {
        const std::string json = core::serializeAudioErrorJson("store_failed");
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    const std::string json = core::serializeAudioSavedJson();
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

esp_err_t audioStereoEnhancePostHandler(httpd_req_t* req)
{
    return audioEnhancePostHandler(req, true);
}

esp_err_t audioBassEnhancePostHandler(httpd_req_t* req)
{
    return audioEnhancePostHandler(req, false);
}

/**
 * @brief    audioBeepPostHandler — toggle the ADAU1701 Beep1 tone generator.
 *
 * @dname    audioBeepPostHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate live-only safeload; does not touch AudioProfile or NVS.
 *
 * @author   Michele Bigi
 * @date     2026-08-07
 */
esp_err_t audioBeepPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->audio == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    std::array<char, 128> body{};
    if (!readRequestBody(req, body)) {
        httpd_resp_set_status(req, "400 Bad Request");
        return httpd_resp_send(req, nullptr, 0);
    }

    const auto parsed = core::parseBeepEnabledJson(std::string_view(body.data()));
    if (!parsed) {
        const std::string json =
            core::serializeAudioErrorJson(parseErrorToken(parsed.error()));
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    if (auto applied = ctx->audio->setBeepEnabled(*parsed); !applied) {
        const std::string json = core::serializeAudioErrorJson("dsp_failed");
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    const std::string json = core::serializeAudioSavedJson();
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    powerGetHandler — serve GET /api/system/power as JSON.
 *
 * @dname    powerGetHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate reads AudioService::powerState(); no I/O with the chips.
 *
 * @author   Michele Bigi
 * @date     2026-10-21
 */
esp_err_t powerGetHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->audio == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    const std::string json =
        core::serializePowerStateJson(ctx->audio->powerState());
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    powerPostHandler — handle POST /api/system/power (on / standby).
 *
 * @dname    powerPostHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate live-only master mute/unmute via AudioService::setPowerState();
 *           does not touch AudioProfile or NVS.
 *
 * Soft standby only: the ESP32 and the HTTP server keep running so the
 * same route can switch the radio back on.
 *
 * @author   Michele Bigi
 * @date     2026-10-21
 */
esp_err_t powerPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->audio == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    std::array<char, 128> body{};
    if (!readRequestBody(req, body)) {
        httpd_resp_set_status(req, "400 Bad Request");
        return httpd_resp_send(req, nullptr, 0);
    }

    const auto parsed = core::parsePowerStateJson(std::string_view(body.data()));
    if (!parsed) {
        const std::string json =
            core::serializeAudioErrorJson(parseErrorToken(parsed.error()));
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    if (auto applied = ctx->audio->setPowerState(*parsed); !applied) {
        const std::string json = core::serializeAudioErrorJson("dsp_failed");
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    const std::string json = core::serializePowerStateJson(*parsed);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    afFollowGetHandler — serve GET /api/tuner/af as JSON.
 *
 * @dname    afFollowGetHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate reads TunerService::afFollowStats(); no I/O with the chips.
 *
 * @author   Michele Bigi
 * @date     2026-10-21
 */
esp_err_t afFollowGetHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->tuner == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }
    const std::string json =
        core::serializeAfFollowJson(ctx->tuner->afFollowStats());
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    afFollowPostHandler — POST /api/tuner/af {"enabled":bool,
 *           "dab_return_min":0-120}, each key optional.
 *
 * @dname    afFollowPostHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate turns AF/DAB following on/off and sets the FM→DAB return
 *           interval (neither persisted).
 *
 * @author   Michele Bigi
 * @date     2026-10-21
 */
esp_err_t afFollowPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->tuner == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }
    std::array<char, 128> body{};
    if (!readRequestBody(req, body)) {
        httpd_resp_set_status(req, "400 Bad Request");
        return httpd_resp_send(req, nullptr, 0);
    }
    const auto parsed =
        core::parseAfFollowSettingsJson(std::string_view(body.data()));
    if (!parsed) {
        const std::string json =
            core::serializeTunerErrorJson(parseErrorToken(parsed.error()));
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }
    if (parsed->enabled) {
        ctx->tuner->setAfFollowEnabled(*parsed->enabled);
    }
    if (parsed->dabReturnMinutes) {
        ctx->tuner->setDabReturnMinutes(*parsed->dabReturnMinutes);
    }
    return afFollowGetHandler(req);
}

/**
 * @brief    audioLevelsGetHandler — serve GET /api/audio/levels as JSON.
 *
 * @dname    audioLevelsGetHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate Reads all six 1×RTA level meters live on every call -- no
 *           background polling, no caching.
 *
 * @author   Michele Bigi
 * @date     2026-08-25
 */
esp_err_t audioLevelsGetHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->audio == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    const auto levels = ctx->audio->readLevels();
    if (!levels) {
        const std::string json = core::serializeAudioErrorJson("dsp_failed");
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    const std::string json = core::serializeAudioLevelsJson(*levels);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    dspParamsGetHandler — serve GET /api/dsp/params as JSON.
 *
 * @dname    dspParamsGetHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate reads the compiled DSP program's static cell table; no I/O.
 *
 * @author   Michele Bigi
 * @date     2026-08-18
 */
esp_err_t dspParamsGetHandler(httpd_req_t* req)
{
    std::vector<core::DspParamInfo> params;
#if !CONFIG_IDF_TARGET_ESP32S31
    params.reserve(adau1701::kAdau1701ParamTable.size());
    for (const auto& entry : adau1701::kAdau1701ParamTable) {
        params.push_back(core::DspParamInfo{entry.name, entry.address});
    }
#endif
    const std::string json = core::serializeDspParamListJson(params);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    dspParamPutHandler — accept PUT /api/dsp/param JSON.
 *
 * @dname    dspParamPutHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate live-only safeload write; not part of AudioProfile, never
 *           persisted. No domain validation on the value — same trust
 *           level as SigmaStudio's own Remote Connection.
 *
 * @author   Michele Bigi
 * @date     2026-08-18
 */
esp_err_t dspParamPutHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->audio == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    std::array<char, 128> body{};
    if (!readRequestBody(req, body)) {
        httpd_resp_set_status(req, "400 Bad Request");
        return httpd_resp_send(req, nullptr, 0);
    }

    const auto parsed =
        core::parseDspParamWriteJson(std::string_view(body.data()));
    if (!parsed) {
        const std::string json =
            core::serializeDspParamErrorJson(parseErrorToken(parsed.error()));
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

#if CONFIG_IDF_TARGET_ESP32S31
    const std::optional<unsigned> address; // no named table on the ADAU1452 yet
#else
    const auto address = adau1701::findAdau1701ParamAddress(parsed->name);
#endif
    if (!address) {
        const std::string json =
            core::serializeDspParamErrorJson("unknown_param");
        httpd_resp_set_status(req, "404 Not Found");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    if (auto applied = ctx->audio->writeRawParam(*address, parsed->value);
        !applied) {
        const std::string json =
            core::serializeDspParamErrorJson("dsp_failed");
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    const std::string json = core::serializeAudioSavedJson();
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    phoneStreamPutHandler — receive raw PCM audio from a phone app.
 *
 * @dname    phoneStreamPutHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate blocks for the lifetime of the connection, writing each chunk
 *           straight to the shared I2S sink; not part of AudioProfile,
 *           nothing persisted.
 *
 * Body: raw interleaved 16-bit little-endian PCM, stereo, 48 kHz, no
 * header or framing — just samples. Send with chunked transfer encoding
 * (no Content-Length needed) and close the connection to stop the stream.
 * Rejected with 409 if the web radio stream (or another phone stream)
 * currently owns the I2S sink.
 *
 * @author   Michele Bigi
 * @date     2026-08-18
 */
esp_err_t phoneStreamPutHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->phoneStream == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }
    if (!ctx->phoneStream->tryAcquire()) {
        httpd_resp_set_status(req, "409 Conflict");
        return httpd_resp_send(req, nullptr, 0);
    }

    constexpr std::size_t kFrameBytes = 4U; // int16 left + int16 right
    std::array<char, 4096> chunk{};
    std::array<std::int16_t, chunk.size() / sizeof(std::int16_t)> frames{};
    std::size_t leftover = 0U; // always < kFrameBytes between reads

    bool ok = true;
    while (true) {
        const int n = httpd_req_recv(req, chunk.data() + leftover,
                                     chunk.size() - leftover);
        if (n <= 0) {
            break; // client closed the connection (or a real error) — done
        }
        const std::size_t available =
            leftover + static_cast<std::size_t>(n);
        const std::size_t usable = available - (available % kFrameBytes);
        if (usable > 0U) {
            std::memcpy(frames.data(), chunk.data(), usable);
            if (!ctx->phoneStream->writePcm16Stereo(frames.data(),
                                                     usable / kFrameBytes)) {
                ok = false;
                break;
            }
        }
        leftover = available - usable;
        if (leftover > 0U) {
            std::memmove(chunk.data(), chunk.data() + usable, leftover);
        }
    }

    ctx->phoneStream->release();
    if (!ok) {
        httpd_resp_set_status(req, "500 Internal Server Error");
        return httpd_resp_send(req, nullptr, 0);
    }
    return httpd_resp_send(req, nullptr, 0);
}

/**
 * @brief    streamingGetHandler — serve GET /api/streaming as JSON.
 *
 * @dname    streamingGetHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate reads route context web radio service snapshot.
 *
 * @author   Michele Bigi
 * @date     2026-08-08
 */
esp_err_t streamingGetHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->webRadio == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }
    const std::string json =
        core::serializeWebRadioJson(ctx->webRadio->config(),
                                    ctx->webRadio->status());
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    streamingPostHandler — accept POST /api/streaming JSON.
 *
 * @dname    streamingPostHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate persists config to NVS and updates the live streaming task
 *           config; takes effect without a reboot.
 *
 * @author   Michele Bigi
 * @date     2026-08-08
 */
esp_err_t streamingPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->webRadio == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    std::array<char, 512> body{};
    if (!readRequestBody(req, body)) {
        httpd_resp_set_status(req, "400 Bad Request");
        return httpd_resp_send(req, nullptr, 0);
    }

    const auto parsed =
        core::parseWebRadioConfigJson(std::string_view(body.data()));
    if (!parsed) {
        const std::string json =
            core::serializeWebRadioErrorJson(parseErrorToken(parsed.error()));
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    if (auto applied = ctx->webRadio->setConfig(*parsed); !applied) {
        const std::string json =
            core::serializeWebRadioErrorJson("store_failed");
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    const std::string json =
        core::serializeWebRadioJson(*parsed, ctx->webRadio->status());
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    indexGetHandler — serve gzipped setup page from flash.
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate none; reads embedded www/index.html.gz blob.
 *
 * @author   Michele Bigi
 * @date     2026-07-06
 */
esp_err_t indexGetHandler(httpd_req_t* req)
{
    const size_t length =
        static_cast<size_t>(index_html_gz_end - index_html_gz_start);
    httpd_resp_set_type(req, "text/html");
    httpd_resp_set_hdr(req, "Content-Encoding", "gzip");
    return httpd_resp_send(req,
                           reinterpret_cast<const char*>(index_html_gz_start),
                           length);
}

/**
 * @brief    wifiPostHandler — accept POST /api/wifi provisioning JSON.
 *
 * @dname    wifiPostHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate uses route context secure store for persistence.
 *
 * @author   Michele Bigi
 * @date     2026-07-06
 */
esp_err_t wifiPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->store == nullptr) {
        httpd_resp_set_status(req, "500 Internal Server Error");
        return httpd_resp_send(req, nullptr, 0);
    }

    std::array<char, 512> body{};
    const int contentLen = req->content_len;
    if (contentLen <= 0 || contentLen >= static_cast<int>(body.size())) {
        const std::string json =
            core::serializeWifiProvisionErrorJson("invalid_json");
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    int received = 0;
    while (received < contentLen) {
        const int chunk = httpd_req_recv(req, body.data() + received,
                                         contentLen - received);
        if (chunk <= 0) {
            const std::string json =
                core::serializeWifiProvisionErrorJson("invalid_json");
            httpd_resp_set_status(req, "400 Bad Request");
            httpd_resp_set_type(req, "application/json");
            return httpd_resp_send(req, json.c_str(), json.size());
        }
        received += chunk;
    }
    body[static_cast<std::size_t>(received)] = '\0';

    const auto parsed =
        core::parseWifiProvisionJson(std::string_view(body.data()));
    if (!parsed) {
        const std::string json = core::serializeWifiProvisionErrorJson(
            parseErrorToken(parsed.error()));
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    if (!ctx->store->saveWifiCredentials(parsed.value())) {
        const std::string json =
            core::serializeWifiProvisionErrorJson("store_failed");
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    const std::string json =
        core::serializeWifiProvisionSavedJson(kRebootDelaySec);
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, json.c_str(), json.size());

    xTaskCreate(rebootTask, "reboot", 2048, nullptr, 5, nullptr);
    return ESP_OK;
}

/**
 * @brief    wifiResetPostHandler — accept POST /api/wifi/reset.
 *
 * @dname    wifiResetPostHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate erases stored STA credentials via the route context store, then
 *          reboots; the next boot finds no credentials and comes up in the
 *          setup SoftAP (igiRadio-<serial>, default AP IP 192.168.4.1),
 *          reachable at its hostname.local once a client mDNS-resolves it
 *          on that network.
 *
 * @author   Michele Bigi
 * @date     2026-09-03
 */
esp_err_t wifiResetPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->store == nullptr) {
        httpd_resp_set_status(req, "500 Internal Server Error");
        return httpd_resp_send(req, nullptr, 0);
    }

    if (!ctx->store->clearWifiCredentials()) {
        const std::string json =
            core::serializeWifiProvisionErrorJson("store_failed");
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    const std::string json =
        std::string(R"({"status":"reset","reboot_in_sec":)")
        + std::to_string(kRebootDelaySec) + "}";
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, json.c_str(), json.size());

    xTaskCreate(rebootTask, "reboot", 2048, nullptr, 5, nullptr);
    return ESP_OK;
}

/**
 * @brief    wifiScanPostHandler — list nearby Wi-Fi access points.
 *
 * @dname    wifiScanPostHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate runs esp_wifi scan via WifiScanner.
 *
 * @author   Michele Bigi
 * @date     2026-08-05
 */
esp_err_t wifiScanPostHandler(httpd_req_t* req)
{
    (void)req;

    auto networks = WifiScanner::scanNearby();
    if (!networks) {
        const std::string json =
            core::serializeWifiScanErrorJson("scan_failed");
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    const std::string json = core::serializeWifiScanJson(*networks);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

[[nodiscard]] bool readDspUpload(httpd_req_t* req,
                                 std::vector<std::uint8_t>& body)
{
    constexpr int kMaxBlobSize = 200 * 1024;
    const int contentLen = req->content_len;
    if (contentLen <= 0 || contentLen > kMaxBlobSize) {
        httpd_resp_set_status(req, "413 Payload Too Large");
        httpd_resp_send(req, nullptr, 0);
        return false;
    }

    body.resize(static_cast<std::size_t>(contentLen));
    int received = 0;
    while (received < contentLen) {
        const int chunk = httpd_req_recv(req,
                                         reinterpret_cast<char*>(body.data())
                                             + received,
                                         contentLen - received);
        if (chunk <= 0) {
            httpd_resp_set_status(req, "400 Bad Request");
            httpd_resp_send(req, nullptr, 0);
            return false;
        }
        received += chunk;
    }
    return true;
}

esp_err_t sendStoredAndReboot(httpd_req_t* req)
{
    const std::string json =
        std::string(R"({"status":"stored","reboot_sec":)")
        + std::to_string(kRebootDelaySec) + "}";
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, json.c_str(), json.size());
    xTaskCreate(rebootTask, "reboot", 2048, nullptr, 5, nullptr);
    return ESP_OK;
}

esp_err_t sendDspStoreFailed(httpd_req_t* req)
{
    httpd_resp_set_status(req, "500 Internal Server Error");
    return httpd_resp_send(req, nullptr, 0);
}

/**
 * @brief    dspProgramPostHandler — store validated ADAU program blob to flash.
 *
 * @dname    dspProgramPostHandler
 * @param    req  HTTP request handle (raw application/octet-stream body).
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate writes the dsp partition; schedules reboot to apply on next boot.
 *
 * @author   Michele Bigi
 * @date     2026-07-07
 */
esp_err_t dspProgramPostHandler(httpd_req_t* req)
{
    std::vector<std::uint8_t> body;
    if (!readDspUpload(req, body)) {
        return ESP_OK;
    }

    const auto parsed = core::parseDspProgramBlob(body);
    if (!parsed) {
        const std::string json = std::string(R"({"error":")")
                                 + core::dspProgramErrorToken(parsed.error())
                                 + R"("})";
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

#if CONFIG_IDF_TARGET_ESP32S31
    if (gDspStore == nullptr || !gDspStore->saveProgram(body)) {
        return sendDspStoreFailed(req);
    }
#else
    if (auto stored = adau1701::FlashDspProgramSource::storeBlob(body); !stored) {
        const std::string json = std::string(R"({"error":")")
                                 + core::dspProgramErrorToken(stored.error())
                                 + R"("})";
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }
#endif
    return sendStoredAndReboot(req);
}

#if CONFIG_IDF_TARGET_ESP32S31
/**
 * @brief    dspProgramDeleteHandler — go back to the EEPROM or built-in program.
 *
 * @dname    dspProgramDeleteHandler
 * @param    req  HTTP request handle.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate clears the uploaded program; schedules a reboot.
 *
 * @author   Michele Bigi
 * @date     2026-11-01
 */
esp_err_t dspProgramDeleteHandler(httpd_req_t* req)
{
    if (gDspStore == nullptr || !gDspStore->clearProgram()) {
        return sendDspStoreFailed(req);
    }
    return sendStoredAndReboot(req);
}

/**
 * @brief    dspEepromPostHandler — store a self boot image to write at boot.
 *
 * @dname    dspEepromPostHandler
 * @param    req  HTTP request handle (raw application/octet-stream body).
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate writes the dsp partition; the next boot writes the EEPROM.
 *
 * @author   Michele Bigi
 * @date     2026-11-01
 */
esp_err_t dspEepromPostHandler(httpd_req_t* req)
{
    constexpr std::uint8_t kSelfBootSentinel = 0xAAU; // data sheet, Figure 40
    std::vector<std::uint8_t> body;
    if (!readDspUpload(req, body)) {
        return ESP_OK;
    }
    if (body[0] != kSelfBootSentinel) {
        httpd_resp_set_status(req, "400 Bad Request");
        return httpd_resp_send(req, nullptr, 0);
    }
    if (gDspStore == nullptr || !gDspStore->saveEepromImage(body)) {
        return sendDspStoreFailed(req);
    }
    return sendStoredAndReboot(req);
}

#endif

/**
 * @brief    otaPostHandler — stream firmware image into inactive OTA slot.
 *
 * @dname    otaPostHandler
 * @param    req  HTTP request handle (raw application/octet-stream body).
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate writes inactive OTA partition; schedules reboot on success.
 *
 * @author   Michele Bigi
 * @date     2026-07-07
 */
esp_err_t otaPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->ota == nullptr) {
        httpd_resp_set_status(req, "500 Internal Server Error");
        return httpd_resp_send(req, nullptr, 0);
    }

    // One OTA app slot (4 MiB, partitions.csv); the old 1.7 MiB cap
    // rejected the ~2.9 MiB image with 413.
    constexpr int kMaxOtaSize = 0x400000;
    const int contentLen = req->content_len;
    if (contentLen <= 0 || contentLen > kMaxOtaSize) {
        httpd_resp_set_status(req, "413 Payload Too Large");
        return httpd_resp_send(req, nullptr, 0);
    }

    ota::OtaService& otaService = *ctx->ota;
    if (auto begun = otaService.beginStream(contentLen); !begun) {
        const std::string json = std::string(R"({"error":")")
                                 + ota::otaErrorToken(begun.error())
                                 + R"("})";
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    std::array<std::uint8_t, 4096> chunk{};
    int received = 0;
    while (received < contentLen) {
        const int toRead = std::min(static_cast<int>(chunk.size()),
                                    contentLen - received);
        const int n = httpd_req_recv(req,
                                     reinterpret_cast<char*>(chunk.data()),
                                     toRead);
        if (n <= 0) {
            otaService.abort();
            httpd_resp_set_status(req, "400 Bad Request");
            return httpd_resp_send(req, nullptr, 0);
        }

        if (auto written = otaService.writeChunk(
                {chunk.data(), static_cast<std::size_t>(n)});
            !written) {
            const char* token = ota::otaErrorToken(written.error());
            if (written.error() == ota::OtaError::WriteFailed) {
                token = core::otaImageErrorToken(otaService.lastImageError());
            }
            const std::string json =
                std::string(R"({"error":")") + token + R"("})";
            httpd_resp_set_status(req, "400 Bad Request");
            httpd_resp_set_type(req, "application/json");
            return httpd_resp_send(req, json.c_str(), json.size());
        }
        received += n;
    }

    if (auto finished = otaService.finishStream(); !finished) {
        const std::string json = std::string(R"({"error":")")
                                 + ota::otaErrorToken(finished.error())
                                 + R"("})";
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    const std::string json =
        std::string(R"({"status":"stored","reboot_sec":)")
        + std::to_string(kRebootDelaySec) + "}";
    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, json.c_str(), json.size());
    xTaskCreate(rebootTask, "reboot", 2048, nullptr, 5, nullptr);
    return ESP_OK;
}

esp_err_t bluetoothStatusGetHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->bluetooth == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }
    auto status = ctx->bluetooth->refreshStatus();
    if (!status) {
        const std::string json =
            core::serializeBluetoothErrorJson(bt1035ErrorToken(status.error()));
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }
    const std::string json = core::serializeBluetoothStatusJson(*status);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/**
 * @brief    bluetoothEnablePostHandler — POST /api/bluetooth/enable.
 *
 * @dname    bluetoothEnablePostHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate boots (or re-boots) the BT1035 module via the route context.
 *
 * @author   Michele Bigi
 * @date     2026-09-03
 */
esp_err_t bluetoothEnablePostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->bluetooth == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }
    if (auto result = ctx->bluetooth->setEnabled(true); !result) {
        const std::string json =
            core::serializeBluetoothErrorJson(bt1035ErrorToken(result.error()));
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"status\":\"enabled\"}", 21);
}

/**
 * @brief    bluetoothDisablePostHandler — POST /api/bluetooth/disable.
 *
 * @dname    bluetoothDisablePostHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate powers down the BT1035 module via the route context.
 *
 * @author   Michele Bigi
 * @date     2026-09-03
 */
esp_err_t bluetoothDisablePostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->bluetooth == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }
    if (auto result = ctx->bluetooth->setEnabled(false); !result) {
        const std::string json =
            core::serializeBluetoothErrorJson(bt1035ErrorToken(result.error()));
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"status\":\"disabled\"}", 22);
}

esp_err_t bluetoothPairPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->bluetooth == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }
    if (auto result = ctx->bluetooth->startPairing(); !result) {
        const std::string json =
            core::serializeBluetoothErrorJson(bt1035ErrorToken(result.error()));
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"status\":\"pairing\"}", 20);
}

esp_err_t bluetoothPairStopPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->bluetooth == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }
    if (auto result = ctx->bluetooth->stopPairing(); !result) {
        const std::string json =
            core::serializeBluetoothErrorJson(bt1035ErrorToken(result.error()));
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"status\":\"idle\"}", 17);
}

esp_err_t bluetoothDisconnectPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->bluetooth == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }
    if (auto result = ctx->bluetooth->disconnect(); !result) {
        const std::string json =
            core::serializeBluetoothErrorJson(bt1035ErrorToken(result.error()));
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"status\":\"disconnected\"}", 24);
}

esp_err_t bluetoothPairedGetHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->bluetooth == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }
    auto devices = ctx->bluetooth->listPaired();
    if (!devices) {
        const std::string json =
            core::serializeBluetoothErrorJson(bt1035ErrorToken(devices.error()));
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }
    const std::string json = core::serializeBluetoothPairedJson(*devices);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

esp_err_t bluetoothScanPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->bluetooth == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    ESP_LOGI(kTag, "bluetooth scan HTTP request");

    std::uint8_t scanSeconds = 45U;
    std::array<char, 128> body{};
    if (readRequestBody(req, body)) {
        const std::string_view payload(body.data());
        const std::string needle = "\"seconds\":";
        const std::size_t start = payload.find(needle);
        if (start != std::string_view::npos) {
            char* end = nullptr;
            const unsigned long raw = std::strtoul(
                payload.data() + start + needle.size(), &end, 10);
            if (end != payload.data() + start + needle.size() && raw >= 1U
                && raw <= 255U) {
                scanSeconds = static_cast<std::uint8_t>(raw);
            }
        }
    }
    ESP_LOGI(kTag, "bluetooth scan HTTP seconds=%u",
             static_cast<unsigned>(scanSeconds));

    auto devices = ctx->bluetooth->scanNearby(scanSeconds);
    if (!devices) {
        ESP_LOGW(kTag, "bluetooth scan failed: %s",
                 bt1035ErrorToken(devices.error()));
        const std::string json =
            core::serializeBluetoothErrorJson(bt1035ErrorToken(devices.error()));
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    ESP_LOGI(kTag, "bluetooth scan HTTP OK: %u device(s)",
             static_cast<unsigned>(devices->size()));
    for (const core::Bt1035ScannedDevice& device : *devices) {
        ESP_LOGI(kTag, "bluetooth scan HTTP result: mac=%s name=%s rssi=%d",
                 device.mac.c_str(),
                 device.name.empty() ? "(no name)" : device.name.c_str(),
                 static_cast<int>(device.rssiDbm));
    }
    const std::string json = core::serializeBluetoothScanJson(*devices);
    ESP_LOGI(kTag, "bluetooth scan JSON length=%u",
             static_cast<unsigned>(json.size()));
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

esp_err_t bluetoothConnectPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->bluetooth == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    std::array<char, 256> body{};
    if (!readRequestBody(req, body)) {
        httpd_resp_set_status(req, "400 Bad Request");
        return httpd_resp_send(req, nullptr, 0);
    }

    const core::BluetoothConnectRequest request =
        core::parseBluetoothConnectRequest(std::string_view(body.data()));
    if (request.mac.empty()) {
        const std::string json =
            core::serializeBluetoothErrorJson("invalid_mac");
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    ESP_LOGI(kTag, "bluetooth connect HTTP mac=%s save=%s",
             request.mac.c_str(), request.save ? "yes" : "no");

    if (auto result = ctx->bluetooth->connectTo(request); !result) {
        const std::string json =
            core::serializeBluetoothErrorJson(bt1035ErrorToken(result.error()));
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"status\":\"connected\"}", 24);
}

esp_err_t bluetoothSpeakerGetHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->bluetooth == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    if (!ctx->bluetooth->hasSavedSpeaker()) {
        const std::string json = core::serializeBluetoothSpeakerJson(nullptr);
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    const auto target = ctx->bluetooth->loadSavedSpeaker();
    if (!target) {
        httpd_resp_set_status(req, "500 Internal Server Error");
        return httpd_resp_send(req, nullptr, 0);
    }

    const std::string json = core::serializeBluetoothSpeakerJson(&(*target));
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

esp_err_t bluetoothSpeakerPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->bluetooth == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    std::array<char, 256> body{};
    if (!readRequestBody(req, body)) {
        httpd_resp_set_status(req, "400 Bad Request");
        return httpd_resp_send(req, nullptr, 0);
    }

    const auto target = core::parseBluetoothSpeakerJson(std::string_view(body.data()));
    if (!target) {
        const std::string json =
            core::serializeBluetoothErrorJson(parseErrorToken(target.error()));
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    if (auto saved = ctx->bluetooth->saveSpeaker(*target); !saved) {
        httpd_resp_set_status(req, "500 Internal Server Error");
        return httpd_resp_send(req, nullptr, 0);
    }

    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"status\":\"saved\"}", 18);
}

esp_err_t bluetoothSpeakerDeleteHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->bluetooth == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    (void)ctx->bluetooth->clearSavedSpeaker();
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"status\":\"cleared\"}", 20);
}

esp_err_t bluetoothReconnectPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->bluetooth == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    ESP_LOGI(kTag, "bluetooth reconnect HTTP request");
    if (auto result = ctx->bluetooth->reconnectSavedSpeaker(true); !result) {
        const std::string json =
            core::serializeBluetoothErrorJson(bt1035ErrorToken(result.error()));
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"status\":\"connected\"}", 24);
}

esp_err_t bluetoothAutoReconnectPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->bluetooth == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    std::array<char, 128> body{};
    (void)readRequestBody(req, body);
    const auto times =
        core::parseBluetoothAutoReconnectJson(std::string_view(body.data()));
    if (!times) {
        const std::string json =
            core::serializeBluetoothErrorJson(parseErrorToken(times.error()));
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    if (auto result = ctx->bluetooth->setAutoReconnect(*times); !result) {
        const std::string json =
            core::serializeBluetoothErrorJson(bt1035ErrorToken(result.error()));
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"status\":\"saved\"}", 18);
}

esp_err_t bluetoothA2dpCodecConfigPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->bluetooth == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    std::array<char, 128> body{};
    (void)readRequestBody(req, body);
    const auto mask = core::parseBluetoothA2dpCodecConfigJson(
        std::string_view(body.data()));
    if (!mask) {
        const std::string json =
            core::serializeBluetoothErrorJson(parseErrorToken(mask.error()));
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    if (auto result = ctx->bluetooth->setA2dpCodecConfig(*mask); !result) {
        const std::string json =
            core::serializeBluetoothErrorJson(bt1035ErrorToken(result.error()));
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    ESP_LOGI(kTag, "A2DP codec config set to bitmask %u — reconnect the "
                   "peer for it to take effect",
             static_cast<unsigned>(*mask));
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"status\":\"saved\"}", 18);
}

esp_err_t bluetoothA2dpCodecGetHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->bluetooth == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }

    const auto codec = ctx->bluetooth->queryA2dpCodec();
    if (!codec) {
        const std::string json =
            core::serializeBluetoothErrorJson(bt1035ErrorToken(codec.error()));
        httpd_resp_set_status(req, "500 Internal Server Error");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }

    const std::string json = core::serializeBluetoothA2dpCodecJson(*codec);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

esp_err_t stationsGetHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->stations == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }
    const std::string json =
        core::serializeStationListJson(ctx->stations->list());
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

esp_err_t stationsPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->stations == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }
    std::array<char, 512> body{};
    if (!readRequestBody(req, body)) {
        httpd_resp_set_status(req, "400 Bad Request");
        return httpd_resp_send(req, nullptr, 0);
    }
    auto parsed = core::parseStationJson(body.data());
    if (!parsed) {
        const std::string json =
            core::serializeStationListErrorJson(parseErrorToken(parsed.error()));
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }
    if (auto added = ctx->stations->add(std::move(*parsed)); !added) {
        const std::string json = core::serializeStationListErrorJson(
            core::stationListErrorToken(added.error()));
        httpd_resp_set_status(req, "409 Conflict");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"status\":\"saved\"}", 18);
}

esp_err_t stationsRemovePostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->stations == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }
    std::array<char, 128> body{};
    if (!readRequestBody(req, body)) {
        httpd_resp_set_status(req, "400 Bad Request");
        return httpd_resp_send(req, nullptr, 0);
    }
    auto parsed = core::parseStationRemoveJson(body.data());
    if (!parsed) {
        const std::string json =
            core::serializeStationListErrorJson(parseErrorToken(parsed.error()));
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }
    if (auto removed = ctx->stations->removeAt(parsed->index); !removed) {
        const std::string json = core::serializeStationListErrorJson(
            core::stationListErrorToken(removed.error()));
        httpd_resp_set_status(req, "404 Not Found");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"status\":\"removed\"}", 20);
}

esp_err_t stationsReorderPostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->stations == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }
    std::array<char, 128> body{};
    if (!readRequestBody(req, body)) {
        httpd_resp_set_status(req, "400 Bad Request");
        return httpd_resp_send(req, nullptr, 0);
    }
    auto parsed = core::parseStationReorderJson(body.data());
    if (!parsed) {
        const std::string json =
            core::serializeStationListErrorJson(parseErrorToken(parsed.error()));
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }
    if (auto moved = ctx->stations->reorder(parsed->fromIndex, parsed->toIndex);
        !moved) {
        const std::string json = core::serializeStationListErrorJson(
            core::stationListErrorToken(moved.error()));
        httpd_resp_set_status(req, "409 Conflict");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"status\":\"reordered\"}", 22);
}

esp_err_t sendJson(httpd_req_t* req, const std::string& json)
{
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.c_str(), json.size());
}

/** Shared reply for preset writes: 200 + the new list, or an error. */
esp_err_t sendPresetResult(httpd_req_t* req,
                           const std::expected<void, core::StoreError>& result)
{
    if (!result) {
        const bool missing = result.error() == core::StoreError::NotFound;
        httpd_resp_set_status(req, missing ? "404 Not Found"
                                           : "500 Internal Server Error");
        return sendJson(req, core::serializeAudioErrorJson(
                                 missing ? "empty_slot" : "store_failed"));
    }
    return sendJson(req, core::serializePresetListJson(gPresets->bank()));
}

/** 503 when presets are not wired, 400 + reason for a bad body. */
esp_err_t sendPresetUnavailable(httpd_req_t* req)
{
    httpd_resp_set_status(req, "503 Service Unavailable");
    return httpd_resp_send(req, nullptr, 0);
}

esp_err_t sendPresetBadRequest(httpd_req_t* req, core::ParseError error)
{
    httpd_resp_set_status(req, "400 Bad Request");
    return sendJson(req, core::serializeAudioErrorJson(parseErrorToken(error)));
}

/**
 * @brief    presetsGetHandler — GET /api/audio/presets.
 *
 * @dname    presetsGetHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate reads the preset bank through gPresets.
 *
 * @author   Michele Bigi
 * @date     2026-10-27
 */
esp_err_t presetsGetHandler(httpd_req_t* req)
{
    if (gPresets == nullptr) {
        return sendPresetUnavailable(req);
    }
    return sendJson(req, core::serializePresetListJson(gPresets->bank()));
}

/**
 * @brief    presetsApplyHandler — POST /api/audio/presets/apply {"id":N}.
 *
 * @dname    presetsApplyHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate recalls the preset live and persists the profile.
 *
 * @author   Michele Bigi
 * @date     2026-10-27
 */
esp_err_t presetsApplyHandler(httpd_req_t* req)
{
    if (gPresets == nullptr) {
        return sendPresetUnavailable(req);
    }
    std::array<char, 256> body{};
    if (!readRequestBody(req, body)) {
        return sendPresetBadRequest(req, core::ParseError::MissingField);
    }
    const auto id = core::parsePresetIdJson(std::string_view(body.data()));
    if (!id) {
        return sendPresetBadRequest(req, id.error());
    }
    return sendPresetResult(req, gPresets->apply(*id));
}

/**
 * @brief    presetsSaveHandler — POST /api/audio/presets/save
 *           {"slot":N,"name":"..."}: store the live sound in a user slot.
 *
 * @dname    presetsSaveHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate writes the slot to NVS and the EEPROM backup.
 *
 * @author   Michele Bigi
 * @date     2026-10-27
 */
esp_err_t presetsSaveHandler(httpd_req_t* req)
{
    if (gPresets == nullptr) {
        return sendPresetUnavailable(req);
    }
    std::array<char, 256> body{};
    if (!readRequestBody(req, body)) {
        return sendPresetBadRequest(req, core::ParseError::MissingField);
    }
    auto parsed = core::parsePresetSaveJson(std::string_view(body.data()));
    if (!parsed) {
        return sendPresetBadRequest(req, parsed.error());
    }
    return sendPresetResult(
        req, gPresets->saveCurrent(parsed->slot, std::move(parsed->name)));
}

/**
 * @brief    presetsDeleteHandler — POST /api/audio/presets/delete {"slot":N}.
 *
 * @dname    presetsDeleteHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate empties the slot in NVS and the EEPROM backup.
 *
 * @author   Michele Bigi
 * @date     2026-10-27
 */
esp_err_t presetsDeleteHandler(httpd_req_t* req)
{
    if (gPresets == nullptr) {
        return sendPresetUnavailable(req);
    }
    std::array<char, 256> body{};
    if (!readRequestBody(req, body)) {
        return sendPresetBadRequest(req, core::ParseError::MissingField);
    }
    const auto slot = core::parsePresetSlotJson(std::string_view(body.data()));
    if (!slot) {
        return sendPresetBadRequest(req, slot.error());
    }
    return sendPresetResult(req, gPresets->erase(*slot));
}

/**
 * @brief    presetsDefaultsHandler — POST /api/audio/presets/defaults
 *           {"radio":N|null,"stream":N|null}.
 *
 * @dname    presetsDefaultsHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate writes the per-input defaults to NVS and the EEPROM backup.
 *
 * @author   Michele Bigi
 * @date     2026-10-27
 */
esp_err_t presetsDefaultsHandler(httpd_req_t* req)
{
    if (gPresets == nullptr) {
        return sendPresetUnavailable(req);
    }
    std::array<char, 256> body{};
    if (!readRequestBody(req, body)) {
        return sendPresetBadRequest(req, core::ParseError::MissingField);
    }
    const auto parsed =
        core::parsePresetDefaultsJson(std::string_view(body.data()));
    if (!parsed) {
        return sendPresetBadRequest(req, parsed.error());
    }
    return sendPresetResult(req,
                            gPresets->setDefaults(parsed->radio, parsed->stream));
}

esp_err_t sendStatus(httpd_req_t* req, const char* status, const char* json)
{
    httpd_resp_set_status(req, status);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_sendstr(req, json);
}

#if CONFIG_IDF_TARGET_ESP32S31
/**
 * @brief    dspFeaturesGetHandler — GET /api/dsp/features (v2 settings).
 *
 * @dname    dspFeaturesGetHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate reads through gDspFeatures.
 *
 * @author   Michele Bigi
 * @date     2026-12-10
 */
esp_err_t dspFeaturesGetHandler(httpd_req_t* req)
{
    if (gDspFeatures == nullptr) {
        return sendStatus(req, "503 Service Unavailable", "{}");
    }
    return sendJson(req, gDspFeatures->featuresJson());
}

/**
 * @brief    dspFeaturesPutHandler — PUT /api/dsp/features, partial update.
 *
 * @dname    dspFeaturesPutHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate applies and stores the settings through gDspFeatures.
 *
 * @author   Michele Bigi
 * @date     2026-12-10
 */
esp_err_t dspFeaturesPutHandler(httpd_req_t* req)
{
    if (gDspFeatures == nullptr) {
        return sendStatus(req, "503 Service Unavailable", "{}");
    }
    static std::array<char, 1024> body{}; // httpd runs one handler at a time
    if (!readRequestBody(req, body)) {
        return sendStatus(req, "400 Bad Request", R"({"error":"empty_body"})");
    }
    const auto json = gDspFeatures->setFeatures(std::string_view(body.data()));
    if (!json) {
        return sendStatus(req, "400 Bad Request",
                          R"({"error":"invalid_features"})");
    }
    return sendJson(req, *json);
}

/**
 * @brief    dspVuGetHandler — GET /api/dsp/vu (meters and analyser bands).
 *
 * @dname    dspVuGetHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate reads the DSP meters through gDspFeatures.
 *
 * @author   Michele Bigi
 * @date     2026-12-10
 */
esp_err_t dspVuGetHandler(httpd_req_t* req)
{
    if (gDspFeatures == nullptr) {
        return sendStatus(req, "503 Service Unavailable", "{}");
    }
    return sendJson(req, gDspFeatures->vuJson());
}
#endif

/**
 * @brief    alarmsGetHandler — GET /api/alarms (table, clock, next alarm).
 *
 * @dname    alarmsGetHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate reads the alarm table through gAlarmApi.
 *
 * @author   Michele Bigi
 * @date     2026-10-26
 */
esp_err_t alarmsGetHandler(httpd_req_t* req)
{
    if (gAlarmApi == nullptr) {
        return sendStatus(req, "503 Service Unavailable", "{}");
    }
    return sendJson(req, gAlarmApi->statusJson());
}

/**
 * @brief    slideGetHandler — GET /api/tuner/slide: current slideshow image.
 *
 * @dname    slideGetHandler
 * @param    req  HTTP request handle (any query string, e.g. ?id=N used by
 *                clients to bust caches, is ignored).
 * @return   ESP_OK on success, or an esp_err_t error code. 404 without a
 *           slide.
 * @pubstate streams the slide from flash through gSlideApi in 2 KB chunks.
 *
 * @author   Michele Bigi
 * @date     2026-10-26
 */
esp_err_t slideGetHandler(httpd_req_t* req)
{
    const auto slide =
        gSlideApi != nullptr ? gSlideApi->current() : std::nullopt;
    if (!slide) {
        return sendStatus(req, "404 Not Found", R"({"error":"no_slide"})");
    }
    gSlideApi->touch();
    httpd_resp_set_type(req, slide->mime == core::SlideMime::Png ? "image/png"
                                                                 : "image/jpeg");
    std::array<std::uint8_t, 2048> chunk{};
    for (std::uint32_t offset = 0U; offset < slide->size;) {
        const std::size_t got = gSlideApi->read(offset, chunk);
        if (got == 0U) {
            break;
        }
        if (httpd_resp_send_chunk(req, reinterpret_cast<const char*>(chunk.data()),
                                  static_cast<ssize_t>(got))
            != ESP_OK) {
            return ESP_FAIL;
        }
        offset += static_cast<std::uint32_t>(got);
    }
    return httpd_resp_send_chunk(req, nullptr, 0);
}

/**
 * @brief    spectrumGetHandler — GET /api/tuner/spectrum (sweep progress).
 *
 * @dname    spectrumGetHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate reads the sweep snapshot through gSpectrum (no tuner lock).
 *
 * @author   Michele Bigi
 * @date     2026-10-26
 */
esp_err_t spectrumGetHandler(httpd_req_t* req)
{
    if (gSpectrum == nullptr) {
        return sendStatus(req, "503 Service Unavailable", "{}");
    }
    return sendJson(req, gSpectrum->json());
}

/**
 * @brief    spectrumPostHandler — POST /api/tuner/spectrum starts a sweep.
 *
 * @dname    spectrumPostHandler
 * @param    req  HTTP request handle; body {"band":"fm"|"dab"}.
 * @return   ESP_OK on success, or an esp_err_t error code. HTTP 202 when
 *           started, 400 bad body, 409 already running, 500 no task.
 * @pubstate starts the sweep task through gSpectrum.
 *
 * @author   Michele Bigi
 * @date     2026-10-26
 */
esp_err_t spectrumPostHandler(httpd_req_t* req)
{
    if (gSpectrum == nullptr) {
        return sendStatus(req, "503 Service Unavailable", "{}");
    }
    std::array<char, 64> body{};
    if (!readRequestBody(req, body)) {
        return sendStatus(req, "400 Bad Request", R"({"error":"empty_body"})");
    }
    const auto band = core::parseSpectrumRequestJson(body.data());
    if (!band) {
        return sendStatus(req, "400 Bad Request", R"({"error":"invalid_band"})");
    }
    const auto started = gSpectrum->start(*band);
    if (!started) {
        return started.error() == core::SpectrumStartError::Busy
                   ? sendStatus(req, "409 Conflict", R"({"error":"busy"})")
                   : sendStatus(req, "500 Internal Server Error",
                                R"({"error":"no_resource"})");
    }
    return sendStatus(req, "202 Accepted", R"({"status":"started"})");
}

/**
 * @brief    alarmsPutHandler — PUT /api/alarms replaces the whole table.
 *
 * @dname    alarmsPutHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate writes the alarm table (NVS) through gAlarmApi.
 *
 * @author   Michele Bigi
 * @date     2026-10-26
 */
esp_err_t alarmsPutHandler(httpd_req_t* req)
{
    if (gAlarmApi == nullptr) {
        return sendStatus(req, "503 Service Unavailable", "{}");
    }
    static std::array<char, 2560> body{}; // httpd runs one handler at a time
    if (!readRequestBody(req, body)) {
        return sendStatus(req, "400 Bad Request", R"({"error":"empty_body"})");
    }
    const auto json = gAlarmApi->replaceTable(std::string_view(body.data()));
    if (!json) {
        return sendStatus(req, "400 Bad Request", R"({"error":"invalid_alarms"})");
    }
    return sendJson(req, *json);
}

/**
 * @brief    sleepGetHandler — GET /api/system/sleep (seconds to standby).
 *
 * @dname    sleepGetHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate reads the sleep timer through gAlarmApi.
 *
 * @author   Michele Bigi
 * @date     2026-10-26
 */
esp_err_t sleepGetHandler(httpd_req_t* req)
{
    if (gAlarmApi == nullptr) {
        return sendStatus(req, "503 Service Unavailable", "{}");
    }
    return sendJson(req, gAlarmApi->sleepJson());
}

/**
 * @brief    sleepPostHandler — POST /api/system/sleep {"minutes":N}.
 *
 * @dname    sleepPostHandler
 * @param    req  HTTP request handle from esp_http_server.
 * @return   ESP_OK on success, or an esp_err_t error code.
 * @pubstate arms (N > 0) or cancels (N = 0) the sleep timer.
 *
 * @author   Michele Bigi
 * @date     2026-10-26
 */
esp_err_t sleepPostHandler(httpd_req_t* req)
{
    if (gAlarmApi == nullptr) {
        return sendStatus(req, "503 Service Unavailable", "{}");
    }
    std::array<char, 64> body{};
    if (!readRequestBody(req, body)) {
        return sendStatus(req, "400 Bad Request", R"({"error":"empty_body"})");
    }
    const auto json = gAlarmApi->setSleep(std::string_view(body.data()));
    if (!json) {
        return sendStatus(req, "400 Bad Request", R"({"error":"invalid_minutes"})");
    }
    return sendJson(req, *json);
}

esp_err_t stationsTunePostHandler(httpd_req_t* req)
{
    auto* ctx = routeContextFrom(req);
    if (ctx == nullptr || ctx->integration == nullptr) {
        httpd_resp_set_status(req, "503 Service Unavailable");
        return httpd_resp_send(req, nullptr, 0);
    }
    std::array<char, 128> body{};
    if (!readRequestBody(req, body)) {
        httpd_resp_set_status(req, "400 Bad Request");
        return httpd_resp_send(req, nullptr, 0);
    }
    auto parsed = core::parseStationRemoveJson(body.data());
    if (!parsed) {
        const std::string json =
            core::serializeStationListErrorJson(parseErrorToken(parsed.error()));
        httpd_resp_set_status(req, "400 Bad Request");
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }
    if (auto tuned = ctx->integration->recallPreset(parsed->index); !tuned) {
        const std::string json = core::serializeTunerErrorJson(
            integrationErrorToken(tuned.error()));
        if (tuned.error() == core::IntegrationError::PresetNotFound) {
            httpd_resp_set_status(req, "404 Not Found");
        } else {
            httpd_resp_set_status(req, "500 Internal Server Error");
        }
        httpd_resp_set_type(req, "application/json");
        return httpd_resp_send(req, json.c_str(), json.size());
    }
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, "{\"status\":\"tuned\"}", 18);
}

} // namespace

SetupWebServer::SetupWebServer()
    : server_(nullptr)
    , store_(nullptr)
    , netState_(NetState::Uninitialized)
    , tuner_(nullptr)
    , audio_(nullptr)
    , bluetooth_(nullptr)
    , stations_(nullptr)
    , integration_(nullptr)
{
}

SetupWebServer::SetupWebServer(SetupWebServer&& other) noexcept
    : server_(other.server_)
    , store_(other.store_)
    , netState_(other.netState_)
    , tuner_(other.tuner_)
    , audio_(other.audio_)
    , bluetooth_(other.bluetooth_)
    , stations_(other.stations_)
    , integration_(other.integration_)
{
    other.server_ = nullptr;
    other.store_ = nullptr;
    other.netState_ = NetState::Uninitialized;
    other.tuner_ = nullptr;
    other.audio_ = nullptr;
    other.bluetooth_ = nullptr;
    other.stations_ = nullptr;
    other.integration_ = nullptr;
}

SetupWebServer& SetupWebServer::operator=(SetupWebServer&& other) noexcept
{
    if (this != &other) {
        if (server_ != nullptr) {
            httpd_stop(server_);
        }
        server_ = other.server_;
        store_ = other.store_;
        netState_ = other.netState_;
        tuner_ = other.tuner_;
        audio_ = other.audio_;
        bluetooth_ = other.bluetooth_;
        stations_ = other.stations_;
        integration_ = other.integration_;
        other.server_ = nullptr;
        other.store_ = nullptr;
        other.netState_ = NetState::Uninitialized;
        other.tuner_ = nullptr;
        other.audio_ = nullptr;
        other.bluetooth_ = nullptr;
        other.stations_ = nullptr;
        other.integration_ = nullptr;
    }
    return *this;
}

SetupWebServer::~SetupWebServer()
{
    if (server_ != nullptr) {
        httpd_stop(server_);
        server_ = nullptr;
    }
}

std::expected<void, NetError> SetupWebServer::start(
    core::ISecureStore& store,
    NetState netState,
    tuner::TunerService& tuner,
    audio::AudioService& audio,
    bluetooth::BluetoothService& bluetooth,
    station::StationService& stations,
    integration::IntegrationService& integration,
    ota::OtaService& ota,
    webradio::WebRadioService& webRadio,
    PhoneStreamSink& phoneStream,
    AntennaCalibration& antennaCalibration,
    core::CompanionChipStatus companionChips,
    const core::DeviceIdentity& deviceIdentity)
{
    if (server_ != nullptr) {
        return {};
    }

    store_ = &store;
    netState_ = netState;
    tuner_ = &tuner;
    audio_ = &audio;
    bluetooth_ = &bluetooth;
    stations_ = &stations;
    integration_ = &integration;
    auto& routeContext = routeContextStorage();
    routeContext.store = &store;
    routeContext.tuner = &tuner;
    routeContext.audio = &audio;
    routeContext.bluetooth = &bluetooth;
    routeContext.stations = &stations;
    routeContext.integration = &integration;
    routeContext.ota = &ota;
    routeContext.webRadio = &webRadio;
    routeContext.phoneStream = &phoneStream;
    routeContext.antennaCalibration = &antennaCalibration;
    routeContext.companionChips = companionChips;
    routeContext.deviceIdentity = deviceIdentity;

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 14336; // +2 KB: 4980 B min free on 0.11.2
    config.max_open_sockets = 3;
    config.max_uri_handlers = 80; // 69 routes registered below as of 0.13.0;
                                   // keep headroom so a silent
                                   // httpd_register_uri_handler failure
                                   // ("no slots left") doesn't quietly drop
                                   // the last-registered route again.
    config.server_port = 80;
    config.lru_purge_enable = true;
    config.recv_wait_timeout = 60;
    config.send_wait_timeout = 60;

    if (httpd_start(&server_, &config) != ESP_OK) {
        ESP_LOGE(kTag, "httpd_start failed");
        routeContext.store = nullptr;
        return std::unexpected(NetError::HttpServerStartFailed);
    }

    void* routeCtx = &routeContext;

    const httpd_uri_t healthUri = {
        .uri = "/api/health",
        .method = HTTP_GET,
        .handler = healthGetHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &healthUri);

    const httpd_uri_t diagUri = {
        .uri = "/api/diag",
        .method = HTTP_GET,
        .handler = diagGetHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &diagUri);

    const httpd_uri_t safeUri = {
        .uri = "/api/system/safe",
        .method = HTTP_POST,
        .handler = safeRestartPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &safeUri);

    const httpd_uri_t indexUri = {
        .uri = "/",
        .method = HTTP_GET,
        .handler = indexGetHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &indexUri);

    const httpd_uri_t wifiUri = {
        .uri = "/api/wifi",
        .method = HTTP_POST,
        .handler = wifiPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &wifiUri);

    const httpd_uri_t wifiScanUri = {
        .uri = "/api/wifi/scan",
        .method = HTTP_POST,
        .handler = wifiScanPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &wifiScanUri);

    const httpd_uri_t wifiResetUri = {
        .uri = "/api/wifi/reset",
        .method = HTTP_POST,
        .handler = wifiResetPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &wifiResetUri);

    const httpd_uri_t tunerStatusUri = {
        .uri = "/api/tuner/status",
        .method = HTTP_GET,
        .handler = tunerStatusGetHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &tunerStatusUri);

    const httpd_uri_t tunerServicesUri = {
        .uri = "/api/tuner/services",
        .method = HTTP_GET,
        .handler = tunerServicesGetHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &tunerServicesUri);

    const httpd_uri_t tunerTuneUri = {
        .uri = "/api/tuner/tune",
        .method = HTTP_POST,
        .handler = tunerTunePostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &tunerTuneUri);

    const httpd_uri_t tunerPlayUri = {
        .uri = "/api/tuner/play",
        .method = HTTP_POST,
        .handler = tunerPlayPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &tunerPlayUri);

    const httpd_uri_t tunerSeekUri = {
        .uri = "/api/tuner/seek",
        .method = HTTP_POST,
        .handler = tunerSeekPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &tunerSeekUri);

    const httpd_uri_t tunerScanUri = {
        .uri = "/api/tuner/scan",
        .method = HTTP_POST,
        .handler = tunerScanPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &tunerScanUri);

    const httpd_uri_t tunerFullScanUri = {
        .uri = "/api/tuner/scan/full",
        .method = HTTP_POST,
        .handler = tunerFullScanPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &tunerFullScanUri);

    const httpd_uri_t tunerCalibrateAntennaUri = {
        .uri = "/api/tuner/calibrate-antenna",
        .method = HTTP_POST,
        .handler = tunerCalibrateAntennaPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &tunerCalibrateAntennaUri);

    const httpd_uri_t tunerXtalCalibrateUri = {
        .uri = "/api/tuner/xtal-calibrate",
        .method = HTTP_POST,
        .handler = tunerXtalCalibratePostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &tunerXtalCalibrateUri);

    const httpd_uri_t audioProfileGetUri = {
        .uri = "/api/audio/profile",
        .method = HTTP_GET,
        .handler = audioProfileGetHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &audioProfileGetUri);

    const httpd_uri_t audioProfilePutUri = {
        .uri = "/api/audio/profile",
        .method = HTTP_PUT,
        .handler = audioProfilePutHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &audioProfilePutUri);

    const httpd_uri_t audioResetUri = {
        .uri = "/api/audio/reset",
        .method = HTTP_POST,
        .handler = audioResetPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &audioResetUri);

    const httpd_uri_t audioStereoEnhanceUri = {
        .uri = "/api/audio/stereo-enhance",
        .method = HTTP_POST,
        .handler = audioStereoEnhancePostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &audioStereoEnhanceUri);

    const httpd_uri_t audioBassEnhanceUri = {
        .uri = "/api/audio/bass-enhance",
        .method = HTTP_POST,
        .handler = audioBassEnhancePostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &audioBassEnhanceUri);

    const httpd_uri_t audioBeepUri = {
        .uri = "/api/audio/beep",
        .method = HTTP_POST,
        .handler = audioBeepPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &audioBeepUri);

    const httpd_uri_t audioLevelsUri = {
        .uri = "/api/audio/levels",
        .method = HTTP_GET,
        .handler = audioLevelsGetHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &audioLevelsUri);

    const httpd_uri_t dspParamsUri = {
        .uri = "/api/dsp/params",
        .method = HTTP_GET,
        .handler = dspParamsGetHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &dspParamsUri);

    const httpd_uri_t dspParamUri = {
        .uri = "/api/dsp/param",
        .method = HTTP_PUT,
        .handler = dspParamPutHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &dspParamUri);

    const httpd_uri_t phoneStreamUri = {
        .uri = "/api/stream/phone",
        .method = HTTP_PUT,
        .handler = phoneStreamPutHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &phoneStreamUri);

    const httpd_uri_t streamingGetUri = {
        .uri = "/api/streaming",
        .method = HTTP_GET,
        .handler = streamingGetHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &streamingGetUri);

    const httpd_uri_t streamingPostUri = {
        .uri = "/api/streaming",
        .method = HTTP_POST,
        .handler = streamingPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &streamingPostUri);

    const httpd_uri_t powerGetUri = {
        .uri = "/api/system/power",
        .method = HTTP_GET,
        .handler = powerGetHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &powerGetUri);

    const httpd_uri_t powerPostUri = {
        .uri = "/api/system/power",
        .method = HTTP_POST,
        .handler = powerPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &powerPostUri);

    const httpd_uri_t afFollowGetUri = {
        .uri = "/api/tuner/af",
        .method = HTTP_GET,
        .handler = afFollowGetHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &afFollowGetUri);

    const httpd_uri_t tunerSignalUri = {
        .uri = "/api/tuner/signal",
        .method = HTTP_GET,
        .handler = tunerSignalGetHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &tunerSignalUri);

    const httpd_uri_t afFollowPostUri = {
        .uri = "/api/tuner/af",
        .method = HTTP_POST,
        .handler = afFollowPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &afFollowPostUri);

    const httpd_uri_t dspProgramUri = {
        .uri = "/api/dsp/program",
        .method = HTTP_POST,
        .handler = dspProgramPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &dspProgramUri);
#if CONFIG_IDF_TARGET_ESP32S31
    const httpd_uri_t dspProgramDeleteUri = {
        .uri = "/api/dsp/program",
        .method = HTTP_DELETE,
        .handler = dspProgramDeleteHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &dspProgramDeleteUri);
    const httpd_uri_t dspEepromUri = {
        .uri = "/api/dsp/eeprom",
        .method = HTTP_POST,
        .handler = dspEepromPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &dspEepromUri);
    const httpd_uri_t dspFeatureRoutes[] = {
        {.uri = "/api/dsp/features", .method = HTTP_GET,
         .handler = dspFeaturesGetHandler, .user_ctx = routeCtx},
        {.uri = "/api/dsp/features", .method = HTTP_PUT,
         .handler = dspFeaturesPutHandler, .user_ctx = routeCtx},
        {.uri = "/api/dsp/vu", .method = HTTP_GET,
         .handler = dspVuGetHandler, .user_ctx = routeCtx},
    };
    for (const httpd_uri_t& route : dspFeatureRoutes) {
        httpd_register_uri_handler(server_, &route);
    }
#endif

    const httpd_uri_t otaUri = {
        .uri = "/api/system/ota",
        .method = HTTP_POST,
        .handler = otaPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &otaUri);

    const httpd_uri_t bluetoothStatusUri = {
        .uri = "/api/bluetooth/status",
        .method = HTTP_GET,
        .handler = bluetoothStatusGetHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &bluetoothStatusUri);

    const httpd_uri_t bluetoothEnableUri = {
        .uri = "/api/bluetooth/enable",
        .method = HTTP_POST,
        .handler = bluetoothEnablePostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &bluetoothEnableUri);

    const httpd_uri_t bluetoothDisableUri = {
        .uri = "/api/bluetooth/disable",
        .method = HTTP_POST,
        .handler = bluetoothDisablePostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &bluetoothDisableUri);

    const httpd_uri_t bluetoothPairUri = {
        .uri = "/api/bluetooth/pair",
        .method = HTTP_POST,
        .handler = bluetoothPairPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &bluetoothPairUri);

    const httpd_uri_t bluetoothPairStopUri = {
        .uri = "/api/bluetooth/pair/stop",
        .method = HTTP_POST,
        .handler = bluetoothPairStopPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &bluetoothPairStopUri);

    const httpd_uri_t bluetoothDisconnectUri = {
        .uri = "/api/bluetooth/disconnect",
        .method = HTTP_POST,
        .handler = bluetoothDisconnectPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &bluetoothDisconnectUri);

    const httpd_uri_t bluetoothPairedUri = {
        .uri = "/api/bluetooth/paired",
        .method = HTTP_GET,
        .handler = bluetoothPairedGetHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &bluetoothPairedUri);

    const httpd_uri_t bluetoothScanUri = {
        .uri = "/api/bluetooth/scan",
        .method = HTTP_POST,
        .handler = bluetoothScanPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &bluetoothScanUri);

    const httpd_uri_t bluetoothConnectUri = {
        .uri = "/api/bluetooth/connect",
        .method = HTTP_POST,
        .handler = bluetoothConnectPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &bluetoothConnectUri);

    const httpd_uri_t bluetoothSpeakerGetUri = {
        .uri = "/api/bluetooth/speaker",
        .method = HTTP_GET,
        .handler = bluetoothSpeakerGetHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &bluetoothSpeakerGetUri);

    const httpd_uri_t bluetoothSpeakerPostUri = {
        .uri = "/api/bluetooth/speaker",
        .method = HTTP_POST,
        .handler = bluetoothSpeakerPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &bluetoothSpeakerPostUri);

    const httpd_uri_t bluetoothSpeakerDeleteUri = {
        .uri = "/api/bluetooth/speaker",
        .method = HTTP_DELETE,
        .handler = bluetoothSpeakerDeleteHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &bluetoothSpeakerDeleteUri);

    const httpd_uri_t bluetoothReconnectUri = {
        .uri = "/api/bluetooth/reconnect",
        .method = HTTP_POST,
        .handler = bluetoothReconnectPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &bluetoothReconnectUri);

    const httpd_uri_t bluetoothAutoReconnectUri = {
        .uri = "/api/bluetooth/auto-reconnect",
        .method = HTTP_POST,
        .handler = bluetoothAutoReconnectPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &bluetoothAutoReconnectUri);

    const httpd_uri_t bluetoothA2dpCodecConfigUri = {
        .uri = "/api/bluetooth/a2dp-codec",
        .method = HTTP_POST,
        .handler = bluetoothA2dpCodecConfigPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &bluetoothA2dpCodecConfigUri);

    const httpd_uri_t bluetoothA2dpCodecGetUri = {
        .uri = "/api/bluetooth/a2dp-codec",
        .method = HTTP_GET,
        .handler = bluetoothA2dpCodecGetHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &bluetoothA2dpCodecGetUri);

    const httpd_uri_t stationsGetUri = {
        .uri = "/api/stations",
        .method = HTTP_GET,
        .handler = stationsGetHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &stationsGetUri);

    const httpd_uri_t stationsPostUri = {
        .uri = "/api/stations",
        .method = HTTP_POST,
        .handler = stationsPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &stationsPostUri);

    const httpd_uri_t stationsRemoveUri = {
        .uri = "/api/stations/remove",
        .method = HTTP_POST,
        .handler = stationsRemovePostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &stationsRemoveUri);

    const httpd_uri_t stationsReorderUri = {
        .uri = "/api/stations/reorder",
        .method = HTTP_POST,
        .handler = stationsReorderPostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &stationsReorderUri);

    const httpd_uri_t stationsTuneUri = {
        .uri = "/api/stations/tune",
        .method = HTTP_POST,
        .handler = stationsTunePostHandler,
        .user_ctx = routeCtx,
    };
    httpd_register_uri_handler(server_, &stationsTuneUri);

    registerAlarmRoutes(routeCtx);
    registerSpectrumRoutes(routeCtx);
    registerPresetRoutes(routeCtx);

    ESP_LOGI(kTag, "HTTP server listening on port 80");
    return {};
}

void setDspStoreApi(const DspStoreApi* api) noexcept
{
    gDspStore = api;
}

void setSystemDiagnosticsProvider(SystemDiagnosticsProvider provider) noexcept
{
    gSystemDiagnostics = provider;
}

void setFullDiagnosticsProvider(SystemDiagnosticsProvider provider) noexcept
{
    gFullDiagnostics = provider;
}

void setSafeRestartRequest(SafeRestartRequest request) noexcept
{
    gSafeRestart = request;
}

void setDspFeaturesApi(const DspFeaturesApi* api) noexcept
{
    gDspFeatures = api;
}

void setAlarmApi(const AlarmApi* api) noexcept
{
    gAlarmApi = api;
}

void setPresetService(audio::PresetService* service) noexcept
{
    gPresets = service;
}

void setSpectrumScanService(tuner::SpectrumScanService* service) noexcept
{
    gSpectrum = service;
}

void setSlideApi(const SlideApi* api) noexcept
{
    gSlideApi = api;
}

void SetupWebServer::registerSpectrumRoutes(void* routeCtx)
{
    const httpd_uri_t routes[] = {
        {.uri = "/api/tuner/spectrum", .method = HTTP_GET,
         .handler = spectrumGetHandler, .user_ctx = routeCtx},
        {.uri = "/api/tuner/spectrum", .method = HTTP_POST,
         .handler = spectrumPostHandler, .user_ctx = routeCtx},
        {.uri = "/api/tuner/slide", .method = HTTP_GET,
         .handler = slideGetHandler, .user_ctx = routeCtx},
    };
    for (const httpd_uri_t& route : routes) {
        httpd_register_uri_handler(server_, &route);
    }
}

void SetupWebServer::registerPresetRoutes(void* routeCtx)
{
    const httpd_uri_t routes[] = {
        {.uri = "/api/audio/presets", .method = HTTP_GET,
         .handler = presetsGetHandler, .user_ctx = routeCtx},
        {.uri = "/api/audio/presets/apply", .method = HTTP_POST,
         .handler = presetsApplyHandler, .user_ctx = routeCtx},
        {.uri = "/api/audio/presets/save", .method = HTTP_POST,
         .handler = presetsSaveHandler, .user_ctx = routeCtx},
        {.uri = "/api/audio/presets/delete", .method = HTTP_POST,
         .handler = presetsDeleteHandler, .user_ctx = routeCtx},
        {.uri = "/api/audio/presets/defaults", .method = HTTP_POST,
         .handler = presetsDefaultsHandler, .user_ctx = routeCtx},
    };
    for (const httpd_uri_t& route : routes) {
        httpd_register_uri_handler(server_, &route);
    }
}

void SetupWebServer::registerAlarmRoutes(void* routeCtx)
{
    const httpd_uri_t routes[] = {
        {.uri = "/api/alarms", .method = HTTP_GET,
         .handler = alarmsGetHandler, .user_ctx = routeCtx},
        {.uri = "/api/alarms", .method = HTTP_PUT,
         .handler = alarmsPutHandler, .user_ctx = routeCtx},
        {.uri = "/api/system/sleep", .method = HTTP_GET,
         .handler = sleepGetHandler, .user_ctx = routeCtx},
        {.uri = "/api/system/sleep", .method = HTTP_POST,
         .handler = sleepPostHandler, .user_ctx = routeCtx},
    };
    for (const httpd_uri_t& route : routes) {
        httpd_register_uri_handler(server_, &route);
    }
}

} // namespace net
