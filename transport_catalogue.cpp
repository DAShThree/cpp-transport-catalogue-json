#include "transport_catalogue.h"

#include <unordered_set>

namespace transport {

void TransportCatalogue::AddStop(std::string name, geo::Coordinates coordinates) {
    stops_.push_back({std::move(name), coordinates});
    const Stop* added_stop = &stops_.back();
    stops_name_[added_stop->name] = added_stop;
    buses_by_stop_[added_stop];
}

void TransportCatalogue::AddBus(std::string name, std::vector<std::string_view> stop_names, bool is_roundtrip) {
    std::vector<const Stop*> route;
    route.reserve(stop_names.size());
    for (std::string_view stop_name : stop_names) {
        if (const Stop* stop = FindStop(stop_name)) {
            route.push_back(stop);
        }
    }

    buses_.push_back({std::move(name), std::move(route), is_roundtrip});
    const Bus* added_bus = &buses_.back();
    buses_name_[added_bus->name] = added_bus;

    for (const Stop* stop : added_bus->stops) {
        buses_by_stop_[stop].insert(added_bus->name);
    }
}

const Stop* TransportCatalogue::FindStop(std::string_view name) const {
    auto it = stops_name_.find(name);
    return it != stops_name_.end() ? it->second : nullptr;
}

const Bus* TransportCatalogue::FindBus(std::string_view name) const {
    auto it = buses_name_.find(name);
    return it != buses_name_.end() ? it->second : nullptr;
}

std::optional<BusInfo> TransportCatalogue::GetBusInfo(std::string_view bus_name) const {
    const Bus* bus = FindBus(bus_name);
    if (!bus) {
        return std::nullopt;
    }

    BusInfo info;
    info.stop_count = bus->stops.size();

    std::unordered_set<const Stop*> unique_stops(bus->stops.begin(), bus->stops.end());
    info.unique_stop_count = unique_stops.size();

    double geo_length = 0.0;
    double road_length = 0.0;

    for (size_t i = 0; i + 1 < bus->stops.size(); ++i) {
        const Stop* from = bus->stops[i];
        const Stop* to = bus->stops[i + 1];
        geo_length += geo::ComputeDistance(from->coordinates, to->coordinates);
        road_length += GetDistanceBetweenStops(from, to);
    }

    info.route_length = road_length;
    info.geographic_route_length = geo_length;
    return info;
}

const std::set<std::string_view>& TransportCatalogue::GetBusesByStop(std::string_view stop_name) const {
    static const std::set<std::string_view> empty_set;
    const Stop* stop = FindStop(stop_name);
    if (!stop) {
        return empty_set;
    }
    auto it = buses_by_stop_.find(stop);
    return it != buses_by_stop_.end() ? it->second : empty_set;
}

void TransportCatalogue::SetDistanceBetweenStops(std::string_view from, std::string_view to, double distance) {
    const Stop* stop_from = FindStop(from);
    const Stop* stop_to = FindStop(to);
    if (stop_from && stop_to) {
        distances_[{stop_from, stop_to}] = distance;
    }
}

double TransportCatalogue::GetDistanceBetweenStops(std::string_view from, std::string_view to) const {
    const Stop* stop_from = FindStop(from);
    const Stop* stop_to = FindStop(to);
    if (!stop_from || !stop_to) {
        return 0.0;
    }
    return GetDistanceBetweenStops(stop_from, stop_to);
}

double TransportCatalogue::GetDistanceBetweenStops(const Stop* stop1, const Stop* stop2) const {
    auto it = distances_.find({stop1, stop2});
    if (it != distances_.end()) {
        return it->second;
    }
    auto reverse_it = distances_.find({stop2, stop1});
    if (reverse_it != distances_.end()) {
        return reverse_it->second;
    }
    return geo::ComputeDistance(stop1->coordinates, stop2->coordinates);
}

std::vector<const Bus*> TransportCatalogue::GetAllBuses() const {
    std::vector<const Bus*> result;
    result.reserve(buses_.size());
    for (const Bus& bus : buses_) {
        result.push_back(&bus);
    }
    return result;
}

} // namespace transport