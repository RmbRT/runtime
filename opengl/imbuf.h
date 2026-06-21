#ifndef __db_h_defined
#define __db_h_defined

#include <heap/heap.h>
#include <rgl.h>
#include <env.h>

struct DrawBuffer {
	char * base;
	char * tip;
	char * end;
	unsigned alignment;
	enum GLPrimitive primitive;
};

#define DB_INIT(vertex_type, primitive_type) { .base = NULL, .tip = NULL, .end = NULL, .alignment = alignof(vertex_type), .primitive = primitive_type }

static inline void * db_append(
	struct DrawBuffer * this,
	unsigned size)
{
	if(!this->base)
	{
		unsigned size = 4096;
		this->base = (char *)malloc_region(size, this->alignment, NULL, NULL);
		this->tip = this->base;
		this->end = this->base + size;
	}

	if(this->tip + size > this->end)
	{

		unsigned progress = this->tip - this->base;
		enum { MIN_GROW = 512 * 1024 };
		unsigned newsz = progress + (MIN_GROW < size ? size : MIN_GROW);

		this->base = resize_region(
			this->base,
			newsz,
			this->alignment,
			0, NULL);

		this->end = this->base + newsz;
		this->tip = this->base + progress;
	}

	char * old_tip = this->tip;
	this->tip += size;
	return old_tip;
}

static inline void db_reset(
	struct DrawBuffer * this)
{
	this->tip = this->base;
}

static inline void db_assert_empty(struct DrawBuffer * this)
{
	if(this->tip != this->base) panic("draw buffer not empty!");
}

static inline void db_data(
	struct DrawBuffer const * this,
	RGL_HANDLE(RGLBuffer) buffer)
{
	rgl_buffer_upload(
		buffer,
		this->tip - this->base,
		this->base,
		this->primitive,
		GL_STREAM_DRAW);
}
static inline void db_data_explicit(
	struct DrawBuffer const * this,
	RGL_HANDLE(RGLBuffer) buffer,
	enum GLBufferUsage usage)
{
	rgl_buffer_upload(
		buffer,
		this->tip - this->base,
		this->base,
		this->primitive,
		usage);
}

#define DB_APPENDC(buffer, vtype, count) \
	((struct { vtype v[count]; } *) db_append(buffer, sizeof(vtype) * count))
#define DB_APPEND(buffer, vtype, count) \
	((vtype *) db_append(buffer, sizeof(vtype) * count))
#define DB_COUNT(buffer, vtype) \
	(((buffer)->tip - (buffer)->base) / sizeof(vtype))

#endif