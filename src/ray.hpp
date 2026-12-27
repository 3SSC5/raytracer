#pragma once

#include "vec3.hpp"

class ray {
    private:
        vec3 direction;

    public:
        vec3 origin;

        const vec3& dir() const { return direction; }

        ray(const vec3& o, const vec3& d) : origin {o}, direction {normalize(d)} {}

        vec3 at(double t) const {
            return (origin + (t * direction));
        }
};
