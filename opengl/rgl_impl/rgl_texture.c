#include <rgl_texture.h>
#include <rgl.h>
#include "handlepool.h"
#include "texture.h"


/* Here, we abstract away the texture units of OpenGL.
We support up to 64 texture units. We treat the texture units like a cache. Textures end up in any available texture unit. We differentiate between slots that currently have a texture bound to them for any reason, and slots that specifically contain textures the user requested to use. We first use empty slots, then evict un-requested textures, and only then evict requested textures. This means we only unbind a texture when we run out of texture units. */


static u64 used_texture_slots = 0;
static u8  active_texture_slot = 0;
// TODO: we want to track the different bindings per slot (GL_TEXTURE_2D, cube maps, etc.).
static RGL_HANDLE(RGLTexture) texture_slots[64] = {};
static bool has_temp_texture = false;
static u8 tempEvictionSlot;
static RGL_HANDLE(RGLTexture) tempEvictedTexture = {};
static enum GLTexture tempEvictionBinding;

static struct HandlePool textures = HP_INIT(struct RGLTexture);


void rgl_internal_bind_texture_temporarily(
	enum GLTexture binding,
	struct RGLTexture * texture)
{
	if(has_temp_texture) panic("a temporary texture already exists");

	has_temp_texture = true;

	u8 free_slot = _First0PosU64(used_texture_slots);
	// if any slot is free, we use it instead of evicting something.
	if(free_slot != 64) // TODO: also check for max texture units.
	{
		// NOTE: we intentionally do not mark this slot as used.
		active_texture_slot = free_slot;
		glActiveTexture(GL_TEXTURE0 + free_slot);
		glBindTexture(binding, texture->id);
		return;
	}

	// Last resort: evict a texture and remember it.
	glBindTexture(binding, texture->id);
	tempEvictionSlot = active_texture_slot;
	tempEvictionBinding = binding;
	tempEvictedTexture = texture_slots[tempEvictionSlot];
	texture_slots[tempEvictionSlot].ptr = texture;
}
void rgl_internal_unbind_temporary_texture()
{
	if(!has_temp_texture) panic("no temporary texture exists");
	has_temp_texture = false;

	// We might not actually have evicted a texture.
	if(!RGL_EXISTS(tempEvictedTexture)) return;

	if(tempEvictionSlot != active_texture_slot) panic("this should never happen");

	texture_slots[tempEvictionSlot] = tempEvictedTexture;
	glBindTexture(tempEvictionBinding, tempEvictedTexture.ptr->id);
	tempEvictedTexture = RGL_NULL(RGLTexture);
}

u8 rgl_internal_bind_texture(
	struct RGLTexture * texture,
	u64 blocked_texture_units)
{
	if(has_temp_texture) panic("forgot to unbind temp texture!");
	// If we already have the texture bound somewhere, activate that unit.
	if(texture->bindings)
	{
		u8 slot = _PopcountU64(texture->bindings-1);
		if(active_texture_slot != slot)
		{
			active_texture_slot = slot;
			logint("glActiveTexture", slot);
			glActiveTexture(GL_TEXTURE0 + slot);
		}
		return slot;
	}

	// Else select the first free slot.
	u64 first_unused_slot_bit = _First0BitU64(used_texture_slots);
	u8 first_unused_slot;
	if(!first_unused_slot_bit) // or free up the first unintentionally used slot.
	{
		// TODO: what if all slots are intentionally used? If this is an intentional bind, then that's invalid, as it means we requested more active slots than are available. If it's a temporary bind, there only needs to be one eviction at most, but we have to remember it and restore it afterwards. If we already have one such eviction ongoing, then that's a logic error.
		first_unused_slot_bit = _First0BitU64(~blocked_texture_units);
		first_unused_slot = _PopcountU64(first_unused_slot_bit -1);

		if(!first_unused_slot_bit)
			panic("tried to bind a texture while all texture units are marked as protected");
	} else {
		first_unused_slot = _PopcountU64(first_unused_slot_bit - 1);
	}

	texture->bindings |= first_unused_slot_bit;
	texture_slots[first_unused_slot] = (RGL_HANDLE(RGLTexture)) {texture};
	used_texture_slots |= first_unused_slot_bit;
	active_texture_slot = first_unused_slot;
	logint("glActiveTexture", first_unused_slot);
	logint("               .bind", texture->id);
	glActiveTexture(GL_TEXTURE0 + first_unused_slot);
	glBindTexture(texture->config.type, texture->id);

	return first_unused_slot;
}

static struct RGLTextureParams const RGL_DEFAULT_TEXTURE_PARAMS = {
	.type = GL_TEXTURE_2D,
	.min_filter = GL_LINEAR,
	.mag_filter = GL_NEAREST,
	.wrap_s = GL_REPEAT,
	.wrap_t = GL_REPEAT,
	//.max_mipmap_levels = 0
};
void rgl_new_textures(
	u32                           count,
	RGL_HANDLE(RGLTexture)        handles        [],
	struct RGLTextureParams const opt_init_values[])
{
	handle_pool_alloc(&textures, count, (void**)handles);

	GLHandle * buffer = (GLHandle *)malloc_region(sizeof(GLHandle) * count, alignof(GLHandle), NULL, NULL);
	glGenTextures(count, buffer);
	for(unsigned i = 0; i < count; i++)
	{
		logint("new_textures", buffer[i]);
		handles[i].ptr->id = buffer[i];
	}
	free_region(buffer);

	if(opt_init_values)
		for(unsigned i = 0; i < count; i++)
			rgl_texture_reconfigure(
				handles[i],
				opt_init_values[i],
				RGL_ALL_TEXTURE_FIELDS);
	else
		for(unsigned i = 0; i < count; i++)
			handles[i].ptr->config = RGL_DEFAULT_TEXTURE_PARAMS;
}


void rgl_texture_reconfigure(
	RGL_HANDLE(RGLTexture) texture,
	struct RGLTextureParams parameters,
	u64 fields_to_update)
{
	(void) fields_to_update;

	texture.ptr->config = parameters;

	rgl_internal_bind_texture_temporarily(GL_TEXTURE_2D, texture.ptr);
	enum GLTexture binding = GL_TEXTURE_2D;
	glTexParameteri(binding, GL_TEXTURE_MIN_FILTER, parameters.min_filter);
	glTexParameteri(binding, GL_TEXTURE_MAG_FILTER, parameters.mag_filter);
	glTexParameteri(binding, GL_TEXTURE_WRAP_S,     parameters.wrap_s);
	glTexParameteri(binding, GL_TEXTURE_WRAP_T,     parameters.wrap_t);
	rgl_internal_unbind_temporary_texture();
}

void rgl_texture_upload(
	RGL_HANDLE(RGLTexture) texture,
	enum GLPixelFormat format,
	u16 width, u16 height,
	enum GLPixelType storage,
	u8 mip_levels,
	void const * const mip_pixels[])
{
	struct RGLTexture * tex = texture.ptr;
	if(!tex->id) panic("this hsould never happen");

	GLenum target = GL_TEXTURE_2D;

	tex->hasImage    = true;
	tex->imageWidth  = width;
	tex->imageHeight = height;
	//tex->config.max_mipmap_levels = mip_levels;

	rgl_internal_bind_texture_temporarily(target, tex);
	glTexParameteri(target, GL_TEXTURE_BASE_LEVEL, 0);
	glTexParameteri(target, GL_TEXTURE_MAX_LEVEL, mip_levels-1);

	for(unsigned i = 0; i < mip_levels; i++)
		glTexImage2D(
			GL_TEXTURE_2D, i,
			format,
			width, height, 0,
			format,
			storage,
			mip_pixels[i]);

	rgl_internal_unbind_temporary_texture();
}