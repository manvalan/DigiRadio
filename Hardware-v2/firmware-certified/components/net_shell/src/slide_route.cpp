// uses-cert: stamp-file GOLD 536F-AC9A-01AB-CF78
/// @file
/// The slide route: gate, the first block, then the type and the blocks.

#include "net_shell/slide_route.hpp"

#include <algorithm>
#include <span>

#include "api/endpoint_answers.hpp"
#include "api/json_keys.hpp"
#include "api/route_table.hpp"
#include "api/status_answers.hpp"
#include "boot/byte_size.hpp"
#include "boot_shell/http_answer.hpp"
#include "boot_shell/shell_constants.hpp"

namespace net_shell {

namespace {

/// The content type of a picture format.
// uses-cert: stamp GOLD 7A92-3CF0-CE9D-91FC
boot_shell::ContentType typeOf(api::ImageType type)
{
    return type == api::ImageType::Png ? boot_shell::ContentType::Png
                                       : boot_shell::ContentType::Jpeg;
}

/// The answer to a slide that cannot be read.
// uses-cert: stamp GOLD 0AEB-1173-5EAF-2FDA
boot::HttpResponse slideFailure(api::PortFailure failure)
{
    if (failure == api::PortFailure::NotFound) {
        return {boot::HttpStatus::NotFound,
                api::legacyErrorAnswer(api::tokens::kNoSlide)};
    }
    return api::portFailureResponse(api::PortDomain::Tuner, failure);
}

}  // namespace

// uses-cert: stamp GOLD 2496-7C14-F714-49A2
void SlideRoute::onRequest(boot_shell::IEspHttpExchange& exchange)
{
    if (boot::byteSize(exchange.contentLength()) >
        api::kSlideRoutes.front().maxBody) {
        answerNow(exchange, {boot::HttpStatus::PayloadTooLarge,
                             boot_shell::kBodyTooLargeAnswer});
        return;
    }
    if (gate_.verdict(commands::CommandId::RadioRead) !=
        commands::Verdict::Allowed) {
        answerNow(exchange, api::forbiddenResponse());
        return;
    }
    const auto slide = slides_.current();
    if (!slide) {
        answerNow(exchange, slideFailure(slide.error()));
        return;
    }
    sendSlide(exchange, *slide);
}

/// The first block is read before the type is declared, so that a slide
/// already gone is still answered with its status.
// uses-cert: stamp GOLD F84F-AF61-CE9E-E0DB
void SlideRoute::sendSlide(boot_shell::IEspHttpExchange& exchange,
                           const api::SlideInfo& slide)
{
    const auto first = readAt(slide, 0);
    if (!first) {
        answerNow(exchange, slideFailure(first.error()));
        return;
    }
    if (exchange.setContentType(typeOf(slide.type)) &&
        sendBlocks(exchange, slide, *first) && exchange.endChunks()) {
        served_.store(true, std::memory_order_relaxed);
    }
}

// uses-cert: stamp GOLD 2FD5-C27A-79B2-887D
bool SlideRoute::sendBlocks(boot_shell::IEspHttpExchange& exchange,
                            const api::SlideInfo& slide, Block first)
{
    Block offset = 0;
    for (Block count = first; count != 0;
         count = readAt(slide, offset).value_or(0)) {
        const auto block = std::span{chunk_}.first(
            static_cast<std::size_t>(count));
        if (!exchange.sendChunk(block)) {
            return false;
        }
        offset += count;
    }
    return true;
}

/// Zero at the end of the slide.
// uses-cert: stamp GOLD C48E-DB9C-D304-014A
std::expected<SlideRoute::Block, api::PortFailure> SlideRoute::readAt(
    const api::SlideInfo& slide, Block offset)
{
    const Block left = slide.size.value() - offset;
    if (left == 0) {
        return 0;
    }
    const auto room = std::span{chunk_}.first(
        std::min(static_cast<std::size_t>(left), chunk_.size()));
    return slides_
        .read(slide.id, core::Size<core::bytes>{offset}, room)
        .transform(
            [](core::Size<core::bytes> count) { return count.value(); });
}

// uses-cert: stamp GOLD 9828-3CFF-5E00-3D06
void SlideRoute::answerNow(boot_shell::IEspHttpExchange& exchange,
                           const boot::HttpResponse& response)
{
    if (boot_shell::sendAnswer(exchange, response)) {
        served_.store(true, std::memory_order_relaxed);
    }
}

}  // namespace net_shell
