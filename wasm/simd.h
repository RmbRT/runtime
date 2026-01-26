#ifndef __srr_wasm_simd_h_defined
#define __srr_wasm_simd_h_defined

#include <wasm_simd128.h>


#define simd16_t v128_t
#define simd16_load wasm_v128_load
#define simd16_store wasm_v128_store
#define simd16_f4_add wasm_f32x4_add
#define simd16_f4_sub wasm_f32x4_sub
#define simd16_f4_mul wasm_f32x4_mul
#define simd16_f4_div wasm_f32x4_div
#define simd16_f4_sqrt wasm_f32x4_sqrt
#define simd16_f4_or wasm_v128_or
#define simd16_f4_swizzle(v, x,y,z,w) wasm_i32x4_shuffle(v, v, x,y,z,w)
#define simd16_f4_shuffle(v,u, x,y,z,w) wasm_i32x4_shuffle(v, u, x,y,z,w)

#ifdef __cplusplus
extern "C" {
#endif

// Reads out of bounds by 2 entries.
// Should perform 2 cross products every 8 cycles, roughly. So roughly 4 per.
static void simd_cross_product_2pack(
	simd16_t * v1s,
	simd16_t * v2s,
	simd16_t * out,
	unsigned count)
{

#define v1_0 xmm0
#define v2_0 xmm1
#define v1_1 xmm2
#define v2_1 xmm3

#define n1_0 xmm4
#define n2_0 xmm5
#define n1_1 xmm6
#define n2_1 xmm7

#define t1_0 xmm8
#define t1_1 xmm9

#define r1_0 xmm10
#define r1_1 xmm11

#define t2_0 xmm12
#define t2_1 xmm13

#define out_0 xmm14
#define out_1 xmm15

	simd16_t
		xmm0, xmm1, xmm2, xmm3,
		xmm4, xmm5, xmm6, xmm7,
		xmm8, xmm9, xmm10, xmm11,
		xmm12, xmm13, xmm14, xmm15;

	// load the first iteration's vectors. (2-3 throughput, 8 latency)
	v1_0 = v1s[0];
	v2_0 = v2s[0];

	v1_1 = v1s[1];
	v2_1 = v2s[1];
	// 4 registers

	v1s += 2;
	v2s += 2;

	for(unsigned i = 0; i < count; i++)
	{
		// load the next iteration's vectors. (This reads out of bounds).
		n1_0 = v1s[0];
		n2_0 = v2s[0];

		n1_1 = v1s[1];
		n2_1 = v2s[1];
		// 8 registers.

		v1s += 2;
		v2s += 2;


		// calculate this iteration's two cross products.


		{ // cycle 1: shuffle t1.
			t1_0 = wasm_i32x4_shuffle(v1_0, v1_0, 3,0,2,1);
			t1_1 = wasm_i32x4_shuffle(v1_1, v1_1, 3,0,2,1);
		}

		{ // cycle 2: multiply 1's results (v1 * t1), shuffle t2.
			r1_0 = wasm_f32x4_mul(v1_0, t1_0);
			r1_1 = wasm_f32x4_mul(v1_1, t1_1);

			t2_0 = wasm_i32x4_shuffle(v2_0, v2_0, 3,0,2,1);
			t2_1 = wasm_i32x4_shuffle(v2_1, v2_1, 3,0,2,1);
		}

		{ // cycle 3: multiply cycle 2's shuffles (v2 * t2).
			r1_0 = wasm_f32x4_mul(v2_0, t2_0);
			r1_1 = wasm_f32x4_mul(v2_1, t2_1);
		}

		{ // cycle 4: wait for cycle 2's multiplication
		}

		{ // cycle 5: wait for cycle 2's result.
		}

		{ // cycle 6: use cycle 2 & 3's multiplications (r1 - (v2 * t2))
			out_0 = wasm_f32x4_relaxed_nmadd(v2_0, t2_0, r1_0);
			out_1 = wasm_f32x4_relaxed_nmadd(v2_1, t2_1, r1_1);
		}

		{ // cycle 7: wait for cycle 6's result (1/4).
		}

		{ // cycle 8: wait for cycle 6's result (2/4), propagate loads.
			v1_0 = n1_0;
			v2_0 = n2_0;
		}

		{ // cycle 9: wait for cycle 6's result (3/4), propagate loads.
			v1_1 = n1_1;
			v2_1 = n2_1;
		}

		{ // cycle 10: prepare cycle 6's result for writeout.
			out_0 = wasm_i32x4_shuffle(out_0, out_0, 3,0,2,1);
			out_1 = wasm_i32x4_shuffle(out_1, out_1, 3,0,2,1);
		}

		{ // cycle 11: store result.
			out[0] = out_0;
		}
		{ // cycle 12: store result.
			out[1] = out_1;
		}
		out += 2;
	}
}

// crosses two vectors in 9 cycles.
static inline simd16_t simd_cross_product(simd16_t v1, simd16_t v2)
{
	// cycle 1
	simd16_t t0 = wasm_i32x4_shuffle(v1, v1, 3,0,2,1);
	simd16_t t1 = wasm_i32x4_shuffle(v2, v2, 3,0,2,1);

	// cycle 2
	simd16_t r0 = wasm_f32x4_mul(v1, t0);
	simd16_t r1 = wasm_f32x4_mul(v2, t1);

	// cycle 3

	// cycle 4

	// cycle 5
	simd16_t t = wasm_f32x4_sub(r0, r1);

	// cycle 6

	// cycle 7

	// cycle 8+9
	return wasm_i32x4_shuffle(t, t, 3,0,2,1);
}

#ifdef __cplusplus
}
#endif

#endif