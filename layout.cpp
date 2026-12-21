#include "layout.hpp"
#include <cmath>
#include <algorithm>
#include  <limits>
namespace {
    struct RectF {
        double x , y , w , h;
    };
    int snap(double v) {
        return static_cast<int>(std::lround(v));
    }
    RectI toCells(const RectF& r) {
        int x0 = snap(r.x);
        int x1 = snap(r.x + r.w);
        int y0 = snap(r.y);
        int y1 = snap(r.y + r.h);
        return RectI{x0,y0,x1-x0,y1-y0};
    }
    double worst(const std::vector<double>& row, double side) {

        double s = 0, rmax = 0, rmin = std::numeric_limits<double>::max();
        if (side <= 0.0 || rmin <= 0.0) return std::numeric_limits<double>::infinity();
        for (double a : row) {
            s += a;
            rmax = std::max(rmax,a);
            rmin = std::min(rmin,a);
        }
        double s2 = s * s, w2 = side * side;
        return std::max(w2 * rmax / s2, s2 / (w2 * rmin));
    }
    std::vector<Placed> squarify(const std::vector<Weighted>& items, RectF area) {
        std::vector<Placed> out;
        double total = 0;
        for (const auto& it : items) total += it.weight;
        if (total <= 0) return out;
        const double scale = area.w * area.h / total;
        RectF rest = area;
        std::size_t i = 0;

        while (i < items.size()) {
            const double side = std::min(rest.w,rest.h);

            std::vector<double> row;
            double prevWorst = std::numeric_limits<double>::infinity();
            std::size_t j = i;
            while (j < items.size()) {
                row.push_back(items[j].weight * scale);
                double w = worst(row,side);
                if (w > prevWorst) {
                    row.pop_back();
                    break;
                }
                prevWorst = w;
                ++j;
            }
            double rowArea = 0;
            for (double a : row) {
                rowArea += a;
            }
            const double thickness = rowArea/side;
            const bool column = rest.w >= rest.h;

            double pos = column ? rest.y : rest.x;
            for (std::size_t k = i; k < j; ++k) {
                double len = items[k].weight * scale / thickness;
                RectF r = column ? RectF{rest.x , pos , thickness , len} : RectF{pos, rest.y, len, thickness};
                out.push_back({items[k].id,toCells(r)});
                pos += len;
            }
            if (column) {
                rest.x += thickness;
                rest.w -= thickness;
            } else {
                rest.y += thickness;
                rest.h -=thickness;
            }
            i = j;
        }
        return out;
    }
}




std::vector<Placed> layoutTreemap( std::vector<Weighted> &items, int cols, int rows) {
    if (cols <= 0 || rows <= 0) return {};

    std::sort(items.begin(), items.end(), [](const Weighted& a, const Weighted& b) {
        return a.weight != b.weight ? a.weight > b.weight : a.id < b.id;
    });

    RectF area{0,0,static_cast<double>(cols),static_cast<double>(rows)};
    return squarify(items,area);
}