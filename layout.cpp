#include "layout.hpp"
#include <cmath>
#include <algorithm>
#include  <limits>
namespace {
    struct RectF {
        double x , y , w , h;
    };

    std::vector<Placed> squarify(const std::vector<Weighted>& items, RectF area) {
        std::vector<Placed> out;
        double total = 0;
        for (const auto& it : items) total += it.weight;
        if (total <= 0) return out;

    }

}




std::vector<Placed> layoutTreemap(const std::vector<Weighted> &items, int cols, int rows) {
    if (cols <= 0 || rows <= 0) return {};

    std::sort(items.begin(), items.end(), [](const Weighted& a, const Weighted& b) {
        return a.weight != b.weight ? a.weight > b.weight : a.id < b.id;
    });

    RectF area{0,0,static_cast<double>(cols),rows* 2.0};

}