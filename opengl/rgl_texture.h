#ifndef __rgl_texture_h_defined
#define __rgl_texture_h_defined
#include "webgl.h"

enum RGLTextureFields: u8 {
	RGL_TEX_TYPE,
	RGL_TEX_MIN_FILTER,
	RGL_TEX_MAG_FILTER,
	RGL_TEX_WRAP_S,
	RGL_TEX_WRAP_T,
	RGL_TEX_MAX_MIPMAP_LEVELS
};

struct RGLTextureParams {
	enum GLTexture       type;
	enum GLTextureFilter min_filter;
	enum GLTextureFilter mag_filter;
	enum GLTextureMode   wrap_s;
	enum GLTextureMode   wrap_t;
	//u8                   max_mipmap_levels;
};

void rgl_texture_sanity_check();

#endif