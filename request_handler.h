#pragma once

#include <optional>
#include <set>
#include <string_view>

#include "domain.h"
#include "map_renderer.h"
#include "svg.h"
#include "transport_catalogue.h"

namespace transport {

class RequestHandler {
public:
    RequestHandler(const TransportCatalogue& db, const renderer::MapRenderer& renderer);

    std::optional<BusInfo> GetBusStat(std::string_view bus_name) const;
    const std::set<std::string_view>* GetBusesByStop(std::string_view stop_name) const;
    svg::Document RenderMap() const;

private:
    const TransportCatalogue& db_;
    const renderer::MapRenderer& renderer_;
};

} // namespace transport