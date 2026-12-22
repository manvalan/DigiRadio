// uses-cert: stamp-file GOLD 742A-8587-297B-33F1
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
// uses-cert: stamp GOLD A50D-BE79-068D-A627
boot_shell::ContentType typeOf(api::ImageType type)
{
    return type == api::ImageType::Png ? boot_shell::ContentType::Png
                                       : boot_shell::ContentType::Jpeg;
}

/// The answer to a slide that cannot be read.
// uses-cert: stamp GOLD 1448-FD9D-A860-4CEF
boot::HttpResponse slideFailure(api::PortFailure failure)
{
    if (failure == api::PortFailure::NotFound) {
        return {boot::HttpStatus::NotFound,
                api::legacyErrorAnswer(api::tokens::kNoSlide)};
    }
    return api::portFailureResponse(api::PortDomain::Tuner, failure);
}

}  // namespace

// uses-cert: stamp GOLD FE06-D323-6E73-6B72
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
// uses-cert: stamp GOLD AA56-01A9-281E-AD7C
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

// uses-cert: stamp GOLD FAA9-AAF9-DC57-4439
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
// uses-cert: stamp GOLD A3F2-F0C2-60C8-8583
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

// uses-cert: stamp GOLD 4A2B-B24F-5017-3C17
void SlideRoute::answerNow(boot_shell::IEspHttpExchange& exchange,
                           const boot::HttpResponse& response)
{
    if (boot_shell::sendAnswer(exchange, response)) {
        served_.store(true, std::memory_order_relaxed);
    }
}

}  // namespace net_shell
