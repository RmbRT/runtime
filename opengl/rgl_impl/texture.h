#ifndef __rgl_impl_texture_h_defined
#define __rgl_impl_texture_h_defined

struct RGLTexture {
	u64 bindings; // bitmask of texture units. Why would a texture be bound to multiple slots, though?
	GLHandle id;
	bool hasImage;
	u16 imageWidth;
	u16 imageHeight;
	struct RGLTextureParams config;
};

u8 rgl_internal_bind_texture(
	struct RGLTexture * texture,
	u64 blocked_texture_units);

void rgl_internal_bind_texture_temporarily(
	enum GLTexture binding,
	struct RGLTexture * texture);
void rgl_internal_unbind_temporary_texture();

#endif