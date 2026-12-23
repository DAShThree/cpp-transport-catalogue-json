#pragma once

#include <iostream>

#include "json.h"
#include "map_renderer.h"
#include "request_handler.h"
#include "transport_catalogue.h"

namespace transport {

class JsonReader {
public:
    explicit JsonReader(std::istream& input);

    void FillCatalogue(TransportCatalogue& catalogue) const;
    void ProcessRequests(const RequestHandler& handler, std::ostream& output) const;
    renderer::RenderSettings GetRenderSettings() const;

private:
    json::Document input_doc_;

    void AddStops(TransportCatalogue& catalogue, const json::Array& base_requests) const;
    void AddDistances(TransportCatalogue& catalogue, const json::Array& base_requests) const;
    void AddBuses(TransportCatalogue& catalogue, const json::Array& base_requests) const;

    json::Node ProcessBusRequest(const RequestHandler& handler, const json::Dict& request) const;
    json::Node ProcessStopRequest(const RequestHandler& handler, const json::Dict& request) const;
    json::Node ProcessMapRequest(const RequestHandler& handler, const json::Dict& request) const;
};

} // namespace transport