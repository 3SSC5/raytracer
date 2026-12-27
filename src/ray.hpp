#pragma once

#include "vec3.hpp"

// A ray P(t) = origin + t * direction, where t is the distance along it.
class ray {
    private:
        // Kept private so it stays unit length; that is what makes t a real distance.
        vec3 direction;

    public:
        vec3 origin;

        const vec3& dir() const { return direction; }

        ray(const vec3& o, const vec3& d) : origin {o}, direction {normalize(d)} {}

        vec3 at(double t) const {
            return (origin + (t * direction));
        }
};
