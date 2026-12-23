#include "json_reader.h"
#include "json_builder.h"

#include <cstdint>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace transport {

using namespace std::literals;

namespace {

svg::Color ParseColor(const json::Node& node) {
    if (node.IsString()) {
        return node.AsString();
    }
    if (node.IsArray()) {
        const auto& arr = node.AsArray();
        uint8_t r = static_cast<uint8_t>(arr[0].AsInt());
        uint8_t g = static_cast<uint8_t>(arr[1].AsInt());
        uint8_t b = static_cast<uint8_t>(arr[2].AsInt());
        if (arr.size() == 3) {
            return svg::Rgb{r, g, b};
        } else if (arr.size() == 4) {
            return svg::Rgba{r, g, b, arr[3].AsDouble()};
        }
    }
    return svg::NoneColor;
}

} // namespace

JsonReader::JsonReader(std::istream& input)
    : input_doc_(json::Load(input)) {
}

void JsonReader::FillCatalogue(TransportCatalogue& catalogue) const {
    const auto& root_map = input_doc_.GetRoot().AsMap();
    auto it = root_map.find("base_requests"s);
    if (it == root_map.end()) {
        return;
    }

    const auto& base_requests = it->second.AsArray();
    AddStops(catalogue, base_requests);
    AddDistances(catalogue, base_requests);
    AddBuses(catalogue, base_requests);
}

renderer::RenderSettings JsonReader::GetRenderSettings() const {
    renderer::RenderSettings settings;
    const auto& root_map = input_doc_.GetRoot().AsMap();
    auto it = root_map.find("render_settings"s);
    if (it == root_map.end()) {
        return settings;
    }

    const auto& dict = it->second.AsMap();
    settings.width = dict.at("width"s).AsDouble();
    settings.height = dict.at("height"s).AsDouble();
    settings.padding = dict.at("padding"s).AsDouble();
    settings.line_width = dict.at("line_width"s).AsDouble();
    settings.stop_radius = dict.at("stop_radius"s).AsDouble();
    settings.bus_label_font_size = dict.at("bus_label_font_size"s).AsInt();

    const auto& bus_offset = dict.at("bus_label_offset"s).AsArray();
    settings.bus_label_offset = {bus_offset[0].AsDouble(), bus_offset[1].AsDouble()};

    settings.stop_label_font_size = dict.at("stop_label_font_size"s).AsInt();
    const auto& stop_offset = dict.at("stop_label_offset"s).AsArray();
    settings.stop_label_offset = {stop_offset[0].AsDouble(), stop_offset[1].AsDouble()};

    settings.underlayer_color = ParseColor(dict.at("underlayer_color"s));
    settings.underlayer_width = dict.at("underlayer_width"s).AsDouble();

    for (const auto& color_node : dict.at("color_palette"s).AsArray()) {
        settings.color_palette.push_back(ParseColor(color_node));
    }

    return settings;
}

void JsonReader::AddStops(TransportCatalogue& catalogue, const json::Array& base_requests) const {
    for (const auto& item : base_requests) {
        const auto& map = item.AsMap();
        if (map.at("type"s).AsString() == "Stop"s) {
            catalogue.AddStop(
                map.at("name"s).AsString(),
                {map.at("latitude"s).AsDouble(), map.at("longitude"s).AsDouble()}
            );
        }
    }
}

void JsonReader::AddDistances(TransportCatalogue& catalogue, const json::Array& base_requests) const {
    for (const auto& item : base_requests) {
        const auto& map = item.AsMap();
        if (map.at("type"s).AsString() == "Stop"s) {
            const std::string& from_name = map.at("name"s).AsString();
            const auto& distances = map.at("road_distances"s).AsMap();
            for (const auto& [to_name, dist_node] : distances) {
                catalogue.SetDistanceBetweenStops(from_name, to_name, dist_node.AsInt());
            }
        }
    }
}

void JsonReader::AddBuses(TransportCatalogue& catalogue, const json::Array& base_requests) const {
    for (const auto& item : base_requests) {
        const auto& map = item.AsMap();
        if (map.at("type"s).AsString() == "Bus"s) {
            const auto& stops_array = map.at("stops"s).AsArray();
            bool is_roundtrip = map.at("is_roundtrip"s).AsBool();

            std::vector<std::string_view> stops;
            stops.reserve(is_roundtrip ? stops_array.size() : stops_array.size() * 2);

            for (const auto& stop_node : stops_array) {
                stops.push_back(stop_node.AsString());
            }

            if (!is_roundtrip && stops_array.size() > 1) {
                for (int i = static_cast<int>(stops_array.size()) - 2; i >= 0; --i) {
                    stops.push_back(stops_array[i].AsString());
                }
            }

            catalogue.AddBus(map.at("name"s).AsString(), std::move(stops), is_roundtrip);
        }
    }
}

void JsonReader::ProcessRequests(const RequestHandler& handler, std::ostream& output) const {
    const auto& root_map = input_doc_.GetRoot().AsMap();
    json::Builder builder;
    auto responses = builder.StartArray();

    auto it = root_map.find("stat_requests"s);
    if (it != root_map.end()) {
        for (const auto& req_node : it->second.AsArray()) {
            const auto& req_map = req_node.AsMap();
            const std::string& type = req_map.at("type"s).AsString();

            if (type == "Bus"s) {
                responses.Value(ProcessBusRequest(handler, req_map).GetValue());
            } else if (type == "Stop"s) {
                responses.Value(ProcessStopRequest(handler, req_map).GetValue());
            } else if (type == "Map"s) {
                responses.Value(ProcessMapRequest(handler, req_map).GetValue());
            }
        }
    }

    json::Print(json::Document{responses.EndArray().Build()}, output);
}

json::Node JsonReader::ProcessBusRequest(const RequestHandler& handler, const json::Dict& request) const {
    int id = request.at("id"s).AsInt();
    const std::string& name = request.at("name"s).AsString();
    auto bus_stat = handler.GetBusStat(name);

    if (!bus_stat) {
        return json::Builder{}
            .StartDict()
                .Key("request_id"s).Value(id)
                .Key("error_message"s).Value("not found"s)
            .EndDict()
            .Build();
    }

    return json::Builder{}
        .StartDict()
            .Key("request_id"s).Value(id)
            .Key("curvature"s).Value(bus_stat->route_length / bus_stat->geographic_route_length)
            .Key("route_length"s).Value(static_cast<int>(bus_stat->route_length))
            .Key("stop_count"s).Value(static_cast<int>(bus_stat->stop_count))
            .Key("unique_stop_count"s).Value(static_cast<int>(bus_stat->unique_stop_count))
        .EndDict()
        .Build();
}

json::Node JsonReader::ProcessStopRequest(const RequestHandler& handler, const json::Dict& request) const {
    int id = request.at("id"s).AsInt();
    const std::string& name = request.at("name"s).AsString();
    const auto* buses = handler.GetBusesByStop(name);

    if (buses == nullptr) {
        return json::Builder{}
            .StartDict()
                .Key("request_id"s).Value(id)
                .Key("error_message"s).Value("not found"s)
            .EndDict()
            .Build();
    }

    json::Builder builder;
    auto dict_ctx = builder.StartDict()
        .Key("request_id"s).Value(id)
        .Key("buses"s).StartArray();

    for (std::string_view bus_name : *buses) {
        dict_ctx.Value(std::string(bus_name));
    }

    return dict_ctx.EndArray().EndDict().Build();
}

json::Node JsonReader::ProcessMapRequest(const RequestHandler& handler, const json::Dict& request) const {
    int id = request.at("id"s).AsInt();

    std::ostringstream strm;
    handler.RenderMap().Render(strm);

    return json::Builder{}
        .StartDict()
            .Key("request_id"s).Value(id)
            .Key("map"s).Value(strm.str())
        .EndDict()
        .Build();
}

} // namespace transport