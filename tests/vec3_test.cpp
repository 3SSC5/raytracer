#include "vec3.hpp"

#include <cstdio>

// Prints the results of some vec3 operations to check by eye.
int main() {
    vec3 defaults;
    vec3 filled(1.2, 3.8, 0.8);
    printf("default = (%lf, %lf, %lf)\n", defaults.x, defaults.y, defaults.z);
    printf("filled  = (%lf, %lf, %lf)\n", filled.x, filled.y, filled.z);

    vec3 filled2(2.3, 4.2, 5.6);
    vec3 sum = filled2 + filled;
    printf("sum     = (%lf, %lf, %lf)\n", sum.x, sum.y, sum.z);

    vec3 test(3, 4, 0);
    vec3 normalized = normalize(test);
    printf("original   = (%lf, %lf, %lf)\n", test.x, test.y, test.z);
    printf("normalized = (%lf, %lf, %lf)\n", normalized.x, normalized.y, normalized.z);

    return 0;
}
