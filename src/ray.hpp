#pragma once

#include "vec3.hpp"

// A ray P(t) = origin + t * direction. The direction is always unit length.
class ray {
    public:
        vec3 origin;

        ray(const vec3& o, const vec3& d) : origin {o}, direction {normalize(d)} {}

        const vec3& dir() const { return direction; }

        vec3 at(double t) const {
            return origin + (t * direction);
        }

    private:
        // Private so that it can't be changed to a non-unit vector.
        vec3 direction;
};
