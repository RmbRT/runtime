#include "imbuf.h"

// somehow, having this function as extern makes the calling code way larger, by around 6 KiB overall, compared to static inline.

#if 0
void * db_append(
	struct DrawBuffer * this,
	unsigned count)
{
	this->count += count;
	u32 size = this->size * count;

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
#endif

void db_flush_and_draw(
	struct DrawBuffer * this,
	RGL_HANDLE(RGLBuffer) buffer)
{
	db_data(this, buffer);
	auto count = this->count;
	rgl_draw(0, count);
	db_reset(this);
}

void db_flush_and_draw_from(
	struct DrawBuffer * this,
	RGL_HANDLE(RGLBuffer) buffer,
	RGL_HANDLE(RGLVertexFetch) fetch)
{
	db_data(this, buffer);
	auto count = this->count;
	rgl_draw_from(fetch, 0, count);
	db_reset(this);
}