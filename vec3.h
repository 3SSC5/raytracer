#pragma once

class vec3 
{
	public: 
		double x;
		double y;
		double z;

	vec3 (): x {0}, y {0}, z {0} {};

	vec3 (double  x_t, double y_t, double z_t)
		: x {x_t}, y {y_t}, z {z_t}
	{}
};