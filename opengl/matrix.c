#include "webgl.h"
#include <simd.h>

void openGlPerspectiveProjMatrix(
	union GLMatrix4f * matrix,
	// atan(fov_x/2)
	float fov_x,
	// atan(fov_y/2)
	float fov_y,
	// near clipping plane, must be > 0.
	float zNear,
	// far clipping plane, must be > zNear.
	float zFar)
{
	/* Our coordinate system (we look towards z+):
	       y+
	       | z+
	       |/
	-x ----+---- x+
	      /|
	    -z |
	      -y

	The GPU divides all transformed coordinates by the initial z (distance).
	Everything within [-1,+1] is displayed.

	We now need to have a linear function that modifies zNear into -zNear, and zFar to zFar: f(zNear) = -zNear, f(zFar) = zFar, as the GPU does f(z)/z.


	y+
	|      (zFar,zFar)
	+-------+
	|      /|
	|     /·|
	0——+—/——+———— x+
	|  |/····
	+--+·····
	| / (zNear,-zNear)
	|/
	+
	|(0,b)

	We now have to find m,b so that f(z) = m*z+b.

		m = (zFar+zNear) / (zFar-zNear)
		b = zFar - zFar*m = ... = 2 * zFar * zNear / (zFar - zNear)
	*/

	float zRange = zFar - zNear;
	float m = (zFar+zNear) / zRange;
	float b = (2 * zFar*zNear) / zRange;
	float x = fov_x;
	float y = fov_y;

	//                           *  x  y  z  1
	matrix->x_axis = (struct Vec4f){x, 0, 0, 0};
	matrix->y_axis = (struct Vec4f){0, y, 0, 0};
	matrix->z_axis = (struct Vec4f){0, 0, m, b};
	matrix->divide = (struct Vec4f){0, 0, 1, 0};
}

static inline simd16_t three_dots(
	simd16_t lhs1,
	simd16_t lhs2,
	simd16_t lhs3,
	simd16_t rhs)
{
	// assume w is 0 for all.
	// hsum lhs1 into x only
	// hsum lhs2 into y only
	// hsum lhs3 into z only
	// or them together.

	lhs1 = simd16_f4_mul(lhs1, rhs);
	lhs2 = simd16_f4_mul(lhs2, rhs);

	lhs3 = simd16_f4_mul(lhs3, rhs);

	simd16_t t1 = simd16_f4_swizzle(lhs1, 1,3,3,3);
	simd16_t t2 = simd16_f4_swizzle(lhs2, 1,3,3,3);

	t1 = simd16_f4_add(lhs1, t1);
	t2 = simd16_f4_add(lhs2, t2);
	simd16_t t3 = simd16_f4_swizzle(lhs3, 1,3,3,3);
	simd16_t u1 = simd16_f4_swizzle(lhs1, 2,3,3,3);

	t3 = simd16_f4_add(lhs3, t3);
	lhs1 = simd16_f4_add(lhs1, u1);
	simd16_t u2 = simd16_f4_swizzle(lhs2, 2,3,3,3);
	simd16_t u3 = simd16_f4_swizzle(lhs3, 2,3,3,3);

	lhs2 = simd16_f4_add(lhs2, u2);
	lhs3 = simd16_f4_add(lhs3, u3);
	lhs1 = simd16_f4_swizzle(lhs1, 0,3,3,3);
	simd16_t result = simd16_f4_shuffle(lhs2, lhs3, 3,0,5,3);
	return simd16_f4_or(lhs1, result);
}

static inline simd16_t simd_norm3(simd16_t v)
{
	v = simd16_f4_mul(v, v);
	simd16_t t = simd16_f4_swizzle(v, 1,2,0,3);
	simd16_t u = simd16_f4_swizzle(v, 2,0,1,3);
	v = simd16_f4_add(v, t);
	v = simd16_f4_add(v, u);
	simd16_t sqrt = simd16_f4_sqrt(v);
	simd16_t div = simd16_f4_div(v, sqrt);
	return simd16_f4_shuffle(div, sqrt, 0,1,2,7); // mask off the last slot (div0).
}

void lookAtMatrix(
	union GLMatrix4f * matrix,
	simd16_t lookFrom,
	simd16_t lookAt,
	simd16_t up)
{
	simd16_t forward = simd_norm3(simd16_f4_sub(lookAt, lookFrom));
	simd16_t right = simd_cross_product(forward, up);
	up = simd_cross_product(forward, right);
	simd16_store(&matrix->x_axis, right);
	simd16_store(&matrix->y_axis, up);
	simd16_store(&matrix->z_axis, forward);
	simd16_store(&matrix->origin, three_dots(right, up, forward, lookFrom));
}