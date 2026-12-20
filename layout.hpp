#pragma once
#include <cstddef>
#include <string>
#include <vector>

struct RectI {
    int x = 0,  y = 0, w = 0, h = 0;
};
struct Weighted {
    std::size_t id;
    double weight;
};
struct Placed {
    std::size_t id;
    RectI rect;
};


std::vector<Placed> layoutTreemap(const std::vector<Weighted>& items, int cols, int rows);