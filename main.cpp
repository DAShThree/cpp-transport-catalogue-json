#include <iostream>

#include "json_reader.h"
#include "map_renderer.h"
#include "request_handler.h"
#include "transport_catalogue.h"

int main() {
    transport::TransportCatalogue catalogue;
    transport::JsonReader reader(std::cin);

    reader.FillCatalogue(catalogue);

    renderer::MapRenderer map_renderer(reader.GetRenderSettings());
    transport::RequestHandler handler(catalogue, map_renderer);

    reader.ProcessRequests(handler, std::cout);

    return 0;
}