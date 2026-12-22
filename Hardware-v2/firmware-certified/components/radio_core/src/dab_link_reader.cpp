// uses-cert: stamp-file GOLD C06F-9D2C-CDBC-93E1
/// @file
/// The linking reader.

#include "radio/dab_link_reader.hpp"

#include <span>

#include "radio/dab_properties.hpp"

namespace radio {

namespace {

/// One query and where its reply goes.
// uses-cert: stamp GOLD 1514-C42B-AD8A-AC44
struct Query {
    SiCommand command;
    std::span<std::uint8_t> buffer;
};

/// Sends the query, parses the reply and keeps it.
template <typename Parsed>
// uses-cert: stamp GOLD 4A62-E5E9-D5B4-AD17
RadioStatus keepReply(TunerLink& link, const Query& query,
                      RadioResult<Parsed> (*parse)(const SiReply&) noexcept,
                      DabLinkStore& store)
{
    return link.query(query.command, query.buffer)
        .and_then(parse)
        .transform([&](const Parsed& read) { store.keep(read); });
}

}  // namespace

// uses-cert: stamp GOLD F7D9-A9D4-5073-064F
RadioStatus DabLinkReader::read(TunerLink& link, DabServiceId service,
                                DabLinkStore& store)
{
    store.forService(service);
    const Property events =
        DabProperties::eventIntSource(DabEventSource::Following);
    return link.send(setProperty(events))
        .and_then([&] {
            return keepReply(link, {dabGetServiceLinking(service), buffer_},
                             &parseServiceLinking, store);
        })
        .and_then([&] {
            return keepReply(link, {dabGetOeServices(service), buffer_},
                             &parseOeServices, store);
        })
        .and_then([&] {
            return keepReply(link, {dabGetFreqInfo(), buffer_},
                             &parseFreqInfo, store);
        });
}

}  // namespace radio
