#include "map_renderer.h"

#include <set>

namespace renderer {

using namespace std::literals;

bool IsZero(double value) {
    return std::abs(value) < EPSILON;
}

MapRenderer::MapRenderer(RenderSettings settings)
    : settings_(std::move(settings)) {
}

svg::Document MapRenderer::RenderSVG(const std::vector<const transport::Bus*>& buses) const {
    svg::Document doc;

    std::vector<const transport::Bus*> sorted_buses = buses;
    std::sort(sorted_buses.begin(), sorted_buses.end(),
              [](const transport::Bus* lhs, const transport::Bus* rhs) {
                  return lhs->name < rhs->name;
              });

    // Собираем уникальные остановки, задействованные в маршрутах, и сортируем их по имени
    auto stop_cmp = [](const transport::Stop* lhs, const transport::Stop* rhs) {
        return lhs->name < rhs->name;
    };
    std::set<const transport::Stop*, decltype(stop_cmp)> unique_stops(stop_cmp);
    std::vector<geo::Coordinates> geo_coords;

    for (const transport::Bus* bus : sorted_buses) {
        for (const transport::Stop* stop : bus->stops) {
            unique_stops.insert(stop);
            geo_coords.push_back(stop->coordinates);
        }
    }

    std::vector<const transport::Stop*> sorted_stops(unique_stops.begin(), unique_stops.end());

    const SphereProjector proj{
        geo_coords.begin(), geo_coords.end(),
        settings_.width, settings_.height, settings_.padding
    };

    if (settings_.color_palette.empty()) {
        return doc;
    }

    // Слой 1: Ломаные линии маршрутов
    size_t color_index = 0;
    for (const transport::Bus* bus : sorted_buses) {
        if (bus->stops.empty()) {
            continue;
        }
        const svg::Color& stroke_color =
            settings_.color_palette[color_index % settings_.color_palette.size()];
        doc.Add(CreateRouteLine(*bus, proj, stroke_color));
        ++color_index;
    }

    // Слой 2: Названия маршрутов у конечных остановок
    AddBusLabels(doc, sorted_buses, proj);

    // Слой 3: Круги остановок
    AddStopCircles(doc, sorted_stops, proj);

    // Слой 4: Названия остановок
    AddStopLabels(doc, sorted_stops, proj);

    return doc;
}

svg::Polyline MapRenderer::CreateRouteLine(const transport::Bus& bus,
                                          const SphereProjector& proj,
                                          const svg::Color& stroke_color) const {
    svg::Polyline line;
    line.SetFillColor(svg::NoneColor)
        .SetStrokeColor(stroke_color)
        .SetStrokeWidth(settings_.line_width)
        .SetStrokeLineCap(svg::StrokeLineCap::ROUND)
        .SetStrokeLineJoin(svg::StrokeLineJoin::ROUND);

    for (const transport::Stop* stop : bus.stops) {
        line.AddPoint(proj(stop->coordinates));
    }

    return line;
}

void MapRenderer::AddBusLabels(svg::Document& doc,
                               const std::vector<const transport::Bus*>& sorted_buses,
                               const SphereProjector& proj) const {
    size_t color_index = 0;
    for (const transport::Bus* bus : sorted_buses) {
        if (bus->stops.empty()) {
            continue;
        }

        const svg::Color& bus_color =
            settings_.color_palette[color_index % settings_.color_palette.size()];
        ++color_index;

        // Определяем конечные остановки (учитывая, что некольцевой маршрут развёрнут в A-B-C-B-A)
        std::vector<const transport::Stop*> endpoints;
        endpoints.push_back(bus->stops.front());
        if (!bus->is_roundtrip) {
            const transport::Stop* second_end = bus->stops[bus->stops.size() / 2];
            if (second_end != bus->stops.front()) {
                endpoints.push_back(second_end);
            }
        }

        for (const transport::Stop* stop : endpoints) {
            svg::Point pos = proj(stop->coordinates);

            svg::Text underlayer;
            underlayer.SetPosition(pos)
                .SetOffset(settings_.bus_label_offset)
                .SetFontSize(settings_.bus_label_font_size)
                .SetFontFamily("Verdana"s)
                .SetFontWeight("bold"s)
                .SetData(bus->name)
                .SetFillColor(settings_.underlayer_color)
                .SetStrokeColor(settings_.underlayer_color)
                .SetStrokeWidth(settings_.underlayer_width)
                .SetStrokeLineCap(svg::StrokeLineCap::ROUND)
                .SetStrokeLineJoin(svg::StrokeLineJoin::ROUND);

            svg::Text label;
            label.SetPosition(pos)
                .SetOffset(settings_.bus_label_offset)
                .SetFontSize(settings_.bus_label_font_size)
                .SetFontFamily("Verdana"s)
                .SetFontWeight("bold"s)
                .SetData(bus->name)
                .SetFillColor(bus_color);

            doc.Add(std::move(underlayer));
            doc.Add(std::move(label));
        }
    }
}

void MapRenderer::AddStopCircles(svg::Document& doc,
                                 const std::vector<const transport::Stop*>& sorted_stops,
                                 const SphereProjector& proj) const {
    for (const transport::Stop* stop : sorted_stops) {
        svg::Circle circle;
        circle.SetCenter(proj(stop->coordinates))
            .SetRadius(settings_.stop_radius)
            .SetFillColor("white"s);
        doc.Add(std::move(circle));
    }
}

void MapRenderer::AddStopLabels(svg::Document& doc,
                                const std::vector<const transport::Stop*>& sorted_stops,
                                const SphereProjector& proj) const {
    for (const transport::Stop* stop : sorted_stops) {
        svg::Point pos = proj(stop->coordinates);

        svg::Text underlayer;
        underlayer.SetPosition(pos)
            .SetOffset(settings_.stop_label_offset)
            .SetFontSize(settings_.stop_label_font_size)
            .SetFontFamily("Verdana"s)
            .SetData(stop->name)
            .SetFillColor(settings_.underlayer_color)
            .SetStrokeColor(settings_.underlayer_color)
            .SetStrokeWidth(settings_.underlayer_width)
            .SetStrokeLineCap(svg::StrokeLineCap::ROUND)
            .SetStrokeLineJoin(svg::StrokeLineJoin::ROUND);

        svg::Text label;
        label.SetPosition(pos)
            .SetOffset(settings_.stop_label_offset)
            .SetFontSize(settings_.stop_label_font_size)
            .SetFontFamily("Verdana"s)
            .SetData(stop->name)
            .SetFillColor("black"s);

        doc.Add(std::move(underlayer));
        doc.Add(std::move(label));
    }
}

}  // namespace renderer