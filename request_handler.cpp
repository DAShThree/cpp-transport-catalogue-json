#include "request_handler.h"

namespace transport {

RequestHandler::RequestHandler(const TransportCatalogue& db, const renderer::MapRenderer& renderer) : db_(db), renderer_(renderer) {}

std::optional<BusInfo> RequestHandler::GetBusStat(std::string_view bus_name) const {
    return db_.GetBusInfo(bus_name);
}

const std::set<std::string_view>* RequestHandler::GetBusesByStop(std::string_view stop_name) const {
    if (db_.FindStop(stop_name) == nullptr) {
        return nullptr;
    }
    return &db_.GetBusesByStop(stop_name);
}

svg::Document RequestHandler::RenderMap() const {
    return renderer_.RenderSVG(db_.GetAllBuses());
}

} // namespace transport