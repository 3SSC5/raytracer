#pragma once

#include "vec3.hpp"
#include "ray.hpp"

class Camera {
    private:
        vec3 position;
        vec3 forward;
        vec3 right;
        vec3 up;

    public:
        Camera (const vec3& pos, const vec3& target): position {pos}, forward {normalize(target - pos)}, 
            right {normalize(cross(forward, vec3(0.0, 1.0, 0.0)))}, up {cross(right, forward)} {}

        ray get_ray(double x, double y) const {
            return ray(position, forward + (x * right) + (y * up));
        }
};