#pragma once

#include <string>
#include <vector>

#include "geo.h"

namespace transport {

struct Stop {
    std::string name;
    geo::Coordinates coordinates;
};
struct Bus {
    std::string name;
    std::vector<const Stop*> stops;
    bool is_roundtrip = false;
};
struct BusInfo {
    std::size_t stop_count;
    std::size_t unique_stop_count;
    double route_length;
    double geographic_route_length;
};

} //namespace transport