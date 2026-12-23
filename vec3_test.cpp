#include "vec3.hpp"
#include <iostream>

int main()
{
	vec3 defaults;
	vec3 filled (1.2, 3.8, 0.8);
	printf("x = %lf, y = %lf, z = %lf\n", defaults.x, defaults.y, defaults.z);
	printf("fx = %lf, fy = %lf, fz = %lf\n", filled.x, filled.y, filled.z);
}