#include "vec3.hpp"
#include <iostream>

// Prints some vec3 results to check by eye.
int main() {
    vec3 defaults;
    vec3 filled(1.2, 3.8, 0.8);
    printf("x = %lf, y = %lf, z = %lf\n", defaults.x, defaults.y, defaults.z);
    printf("fx = %lf, fy = %lf, fz = %lf\n", filled.x, filled.y, filled.z);

    vec3 filled2(2.3, 4.2, 5.6);

    vec3 sum1 = filled2 + filled;
    printf("sum1 = (%lf, %lf, %lf)\n", sum1.x, sum1.y, sum1.z);

    vec3 test(3, 4, 0);
    printf("original = (%lf, %lf, %lf)\n", test.x, test.y, test.z);
    vec3 testnormalize = normalize(test);
    printf("normalized = (%lf, %lf, %lf)\n", testnormalize.x, testnormalize.y, testnormalize.z);
}
