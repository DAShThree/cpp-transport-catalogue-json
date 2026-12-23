#pragma once

#include <deque>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

#include "domain.h"

namespace transport {

struct StopPairHasher {
    size_t operator()(const std::pair<const Stop*, const Stop*>& stops) const {
        auto hash1 = std::hash<const Stop*>{}(stops.first);
        auto hash2 = std::hash<const Stop*>{}(stops.second);
        return hash1 * 33 + hash2;
    }
};

class TransportCatalogue {
public:
    void AddStop(std::string name, geo::Coordinates coordinates);
    void AddBus(std::string name, std::vector<std::string_view> stop_names, bool is_roundtrip);
    const Stop* FindStop(std::string_view name) const;
    const Bus* FindBus(std::string_view name) const;
    std::optional<BusInfo> GetBusInfo(std::string_view bus_name) const;
    const std::set<std::string_view>& GetBusesByStop(std::string_view stop_name) const;
    void SetDistanceBetweenStops(std::string_view from, std::string_view to, double distance);
    double GetDistanceBetweenStops(std::string_view from, std::string_view to) const;
    double GetDistanceBetweenStops(const Stop* stop1, const Stop* stop2) const;
    std::vector<const Bus*> GetAllBuses() const;

private:
    std::deque<Stop> stops_;
    std::deque<Bus> buses_;
    std::unordered_map<std::string_view, const Stop*> stops_name_;
    std::unordered_map<std::string_view, const Bus*> buses_name_;
    std::unordered_map<const Stop*, std::set<std::string_view>> buses_by_stop_;
    std::unordered_map<std::pair<const Stop*, const Stop*>, double, StopPairHasher> distances_;
};

} // namespace transport