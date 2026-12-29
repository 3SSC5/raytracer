#pragma once

#include <algorithm>
#include <limits>

#include "ray.hpp"
#include "vec3.hpp"

class aabb {
    public:
        vec3 lo;
        vec3 hi;

        static constexpr double inf = std::numeric_limits<double>::infinity();

        // Allows for rounding when a ray only just touches the box.
        static constexpr double EPSILON = 1e-9;

        aabb() : lo {inf, inf, inf}, hi {-inf, -inf, -inf} {}

        void grow(const vec3& point) {
            lo.x = std::min(lo.x, point.x);
            lo.y = std::min(lo.y, point.y);
            lo.z = std::min(lo.z, point.z);

            hi.x = std::max(hi.x, point.x);
            hi.y = std::max(hi.y, point.y);
            hi.z = std::max(hi.z, point.z);
        }

        void grow(const aabb& box) {
            lo.x = std::min(lo.x, box.lo.x);
            lo.y = std::min(lo.y, box.lo.y);
            lo.z = std::min(lo.z, box.lo.z);

            hi.x = std::max(hi.x, box.hi.x);
            hi.y = std::max(hi.y, box.hi.y);
            hi.z = std::max(hi.z, box.hi.z);
        }

        bool hit(const ray& casted) const {
            vec3 lo_t = lo - casted.origin;
            vec3 hi_t = hi - casted.origin;

            lo_t.x /= casted.dir().x;
            lo_t.y /= casted.dir().y;
            lo_t.z /= casted.dir().z;

            hi_t.x /= casted.dir().x;
            hi_t.y /= casted.dir().y;
            hi_t.z /= casted.dir().z;

            vec3 enter(std::min(lo_t.x, hi_t.x), std::min(lo_t.y, hi_t.y), std::min(lo_t.z, hi_t.z));
            vec3 leave(std::max(lo_t.x, hi_t.x), std::max(lo_t.y, hi_t.y), std::max(lo_t.z, hi_t.z));

            double enterBox = std::max({enter.x, enter.y, enter.z});
            double leaveBox = std::min({leave.x, leave.y, leave.z});

            return enterBox <= leaveBox + EPSILON && leaveBox >= 0.0;
        }
};
