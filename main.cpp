#include <iostream>

#include "json_reader.h"
#include "map_renderer.h"
#include "request_handler.h"
#include "transport_catalogue.h"

int main() {
    transport::TransportCatalogue catalogue;
    transport::JsonReader json_reader(std::cin);

    json_reader.FillCatalogue(catalogue);
    renderer::MapRenderer map_renderer(json_reader.GetRenderSettings());
    transport::RequestHandler request_handler(catalogue, map_renderer);

    json_reader.ProcessRequests(request_handler, std::cout);
}