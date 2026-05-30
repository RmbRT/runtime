#include <rgl.h>
#include <webgl.h>
#include "handlepool.h"

struct RGLVertexAttribute {
	enum RGLVertexType type;
	GLHandle buffer;
};

struct RGLBuffer {
	GLHandle vbo;
};
static struct HandlePool buffers = HP_INIT(struct RGLBuffer);
void rgl_new_buffers(
	u32                          count,
	RGL_HANDLE(RGLBuffer)        handles        [],
	struct RGLBufferParams const opt_init_values[])
{
	handle_pool_alloc(&buffers, count, (void**)handles);

	GLHandle * buffer = (GLHandle *)malloc_region(sizeof(GLHandle) * count, alignof(GLHandle), NULL, NULL);
	glGenBuffers(count, buffer);
	for(unsigned i = 0; i < count; i++)
	{
		logint("new_buffers", buffer[i]);
		handles[i].ptr->vbo = buffer[i];
	}
	free_region(buffer);

	(void) opt_init_values;
}
static GLenum current_array_vbo_binding = 0;
void rgl_buffer_upload(
	RGL_HANDLE(RGLBuffer) handle,
	GLsize size,
	void const * data,
	enum GLBufferUsage usage)
{
	if(RGL_IS_NULL(handle)) panic("buffer is NULL");

	auto buffer = handle.ptr;
	if(!buffer->vbo) panic("this hsould never happen");

	//if(current_array_vbo_binding != buffer->vbo)
	{
		current_array_vbo_binding = buffer->vbo;
		glBindBuffer(GL_ARRAY_BUFFER, buffer->vbo);
	}

/*
	logint("glBufferData.type", GL_ARRAY_BUFFER);
	logint("            .size", size);
	logint("            .data", (u32)data);
	logint("            .usage", usage);
*/
	glBufferData(GL_ARRAY_BUFFER, size, data, usage);
}

struct RGLVertexAttribLayout {
	enum RGLVertexType type;
	u8 stride;
	u32 instanceDivisor;
	u64 start;
};
static struct HandlePool vertex_layouts = HP_INIT(struct RGLVertexAttribLayout);
void rgl_new_vertex_attrib_layouts(
	u32                                    count,
	RGL_HANDLE(RGLVertexAttribLayout)      handles        [],
	struct RGLVertexAttribLayoutDesc const opt_init_values[])
{
	handle_pool_alloc(&vertex_layouts, count, (void**)handles);

	if(opt_init_values)
		for(unsigned i = 0; i < count; i++)
			rgl_vertex_attrib_layout_configure(handles[i], opt_init_values[i]);
}

struct RGLVertexArray {
	GLHandle vao;
	GLHandle ibo;
	enum GLType index_type;
	// The active attribute slots that a vertex array object is using.
	u32 vertex_attr_mask;
	u32 shader_attr_mask;
	struct RGLVertexAttribPointer layout[16]; // packed array for the slots.
};
static struct HandlePool vertex_arrays = HP_INIT(struct RGLVertexArray);
void rgl_new_vertex_arrays(
	u32 count, RGL_HANDLE(RGLVertexArray) handles[])
{
	static u32 total_count = 0;
	handle_pool_alloc(&vertex_arrays, count, (void**)handles);
	for(unsigned i= 0; i < count; i++)
		handles[i].ptr->vao = ++total_count;
}
void rgl_vertex_attrib_layout_configure(
	RGL_HANDLE(RGLVertexAttribLayout) layout,
	struct RGLVertexAttribLayoutDesc desc)
{
	*layout.ptr = (struct RGLVertexAttribLayout) {
		.type = desc.type,
		.start = desc.start,
		.stride = desc.stride,
		.instanceDivisor = desc.instanceDivisor
	};
}

static CACHELINED struct {
	u8 dim;
	enum GLType type;
	bool normalise;
	u8 bytes;
	u8 alignment;
} const vertex_type_lut[] = {
	[RGL_VXT_U8S]  = {1, GL_UNSIGNED_BYTE, false, 1, 1},
	[RGL_VXT_U8S2] = {2, GL_UNSIGNED_BYTE, false, 2, 1},
	[RGL_VXT_U8S3] = {3, GL_UNSIGNED_BYTE, false, 3, 1},
	[RGL_VXT_U8S4] = {4, GL_UNSIGNED_BYTE, false, 4, 4},

	[RGL_VXT_U8N]  = {1, GL_UNSIGNED_BYTE, true, 1, 1},
	[RGL_VXT_U8N2] = {2, GL_UNSIGNED_BYTE, true, 2, 1},
	[RGL_VXT_U8N3] = {3, GL_UNSIGNED_BYTE, true, 3, 1},
	[RGL_VXT_U8N4] = {4, GL_UNSIGNED_BYTE, true, 4, 4},

	[RGL_VXT_I8S]  = {1, GL_BYTE, false, 1, 1},
	[RGL_VXT_I8S2] = {2, GL_BYTE, false, 2, 1},
	[RGL_VXT_I8S3] = {3, GL_BYTE, false, 3, 1},
	[RGL_VXT_I8S4] = {4, GL_BYTE, false, 4, 4},

	[RGL_VXT_I8N]  = {1, GL_BYTE, true, 1, 1},
	[RGL_VXT_I8N2] = {2, GL_BYTE, true, 2, 1},
	[RGL_VXT_I8N3] = {3, GL_BYTE, true, 3, 1},
	[RGL_VXT_I8N4] = {4, GL_BYTE, true, 4, 4},


	[RGL_VXT_U16S]  = {1, GL_UNSIGNED_SHORT, false, 2, 2},
	[RGL_VXT_U16S2] = {2, GL_UNSIGNED_SHORT, false, 4, 2},
	[RGL_VXT_U16S3] = {3, GL_UNSIGNED_SHORT, false, 6, 2},
	[RGL_VXT_U16S4] = {4, GL_UNSIGNED_SHORT, false, 8, 2},

	[RGL_VXT_U16N]  = {1, GL_UNSIGNED_SHORT, true, 2, 2},
	[RGL_VXT_U16N2] = {2, GL_UNSIGNED_SHORT, true, 4, 2},
	[RGL_VXT_U16N3] = {3, GL_UNSIGNED_SHORT, true, 6, 2},
	[RGL_VXT_U16N4] = {4, GL_UNSIGNED_SHORT, true, 8, 2},

	[RGL_VXT_I16S]  = {1, GL_SHORT, false, 2, 2},
	[RGL_VXT_I16S2] = {2, GL_SHORT, false, 4, 2},
	[RGL_VXT_I16S3] = {3, GL_SHORT, false, 6, 2},
	[RGL_VXT_I16S4] = {4, GL_SHORT, false, 8, 2},

	[RGL_VXT_I16N]  = {1, GL_SHORT, true, 2, 2},
	[RGL_VXT_I16N2] = {2, GL_SHORT, true, 4, 2},
	[RGL_VXT_I16N3] = {3, GL_SHORT, true, 6, 2},
	[RGL_VXT_I16N4] = {4, GL_SHORT, true, 8, 2},

	[RGL_VXT_F]     = {1, GL_FLOAT, false, 4, 4},
	[RGL_VXT_F2]    = {2, GL_FLOAT, false, 8, 4},
	[RGL_VXT_F3]    = {3, GL_FLOAT, false, 12, 4},
	[RGL_VXT_F4]    = {4, GL_FLOAT, false, 16, 4},

	[RGL2_I32S]     = {1, GL_INT, false, 4, 4},
	[RGL2_U32S]     = {1, GL_UNSIGNED_INT, false, 4, 4},

	[RGL2_I2101010SR4] = {4, GL_INT_2_10_10_10_REV,          false, 4, 4},
	[RGL2_I2101010NR4] = {4, GL_INT_2_10_10_10_REV,          true,  4, 4},
	[RGL2_U2101010SR4] = {4, GL_UNSIGNED_INT_2_10_10_10_REV, false, 4, 4},
	[RGL2_U2101010NR4] = {4, GL_UNSIGNED_INT_2_10_10_10_REV, true,  4, 4},

	[RGL2_H]  = {1, GL_HALF_FLOAT, false, 2, 2},
	[RGL2_H2] = {2, GL_HALF_FLOAT, false, 4, 2},
	[RGL2_H3] = {3, GL_HALF_FLOAT, false, 6, 2},
	[RGL2_H4] = {4, GL_HALF_FLOAT, false, 8, 2}
};


static GLHandle active_vao = 0;
static GLHandle active_array_buffer = 0;
static RGL_HANDLE(RGLVertexArray) officially_active_vao = {};
static RGL_HANDLE(RGLVertexArray) inofficially_active_vao = {};

void rgl_internal_vertex_array_enact_layout(
	RGL_HANDLE(RGLVertexArray) handle,
	bool official,
	bool refresh)
{
	if(official) officially_active_vao = handle;
	if(!refresh && handle.ptr == inofficially_active_vao.ptr) return;

	inofficially_active_vao = handle;


	GLHandle vao = handle.ptr->vao;
	if(active_vao != vao) { /*glBindVertexArrayObject(vao);*/ active_vao = vao; }

	auto shader_attr_mask = handle.ptr->shader_attr_mask;
	auto pointers = handle.ptr->layout;


	//logint("enact VAO", vao);
	//logint("         .shader_attr_mask", shader_attr_mask);
	u8 packed_attr = 0;
	for(unsigned i = 0; (1<<i) <= shader_attr_mask; i++)
	{
		if(!((shader_attr_mask) & (1<<i)))
		{
			//logint("skipped attr", i);
			continue;
		}

		if(RGL_EXISTS(pointers[packed_attr].buffer))
		{
			//logint("active attr", i);
			GLHandle vbo = pointers[packed_attr].buffer.ptr->vbo;
			//logint("           .vbo", vbo);
			struct RGLVertexAttribLayout * layout = pointers[packed_attr].layout.ptr;
			auto vertex_type = &vertex_type_lut[layout->type];
			//if(active_array_buffer != vbo)
				{ glBindBuffer(GL_ARRAY_BUFFER, vbo); active_array_buffer = vbo; }

			glVertexAttribPointer(
				i,
				vertex_type->dim,
				vertex_type->type,
				vertex_type->normalise,
				layout->stride,
				layout->start);
			glEnableVertexAttribArray(i);
		} else {
			//logint("fallback attr", i);
			glVertexAttrib4f(i,
				pointers[packed_attr].fallback.x,
				pointers[packed_attr].fallback.y,
				pointers[packed_attr].fallback.z,
				pointers[packed_attr].fallback.w);
			glDisableVertexAttribArray(i);
		}

		++packed_attr;
	}

	if(!handle.ptr->ibo)
	{
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	} else {
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, handle.ptr->ibo);
	}
}

void rgl_vertex_array_configure_layout(
	RGL_HANDLE(RGLVertexArray)          handle,
	u32                                 shader_attr_mask,
	struct RGLVertexAttribPointer const pointers[/*shader*/],
	RGL_HANDLE(RGLBuffer)               index_buffer,
	enum GLType                         indexType)
{
	if(_Countof(handle.ptr->layout) < _PopcountU64(shader_attr_mask))
		panic("too many shader attributes, exceeding fixed buffer.");
	for(unsigned i = 0; i < _PopcountU64(shader_attr_mask); i++)
		handle.ptr->layout[i] = pointers[i];

	if(RGL_EXISTS(index_buffer))
		handle.ptr->ibo = index_buffer.ptr->vbo;
	else
		handle.ptr->ibo = 0;
	handle.ptr->index_type = indexType;

	handle.ptr->shader_attr_mask = shader_attr_mask;

	rgl_internal_vertex_array_enact_layout(handle, false, true);
}

void rgl_vertex_describe(
	u8 attrCount,
	enum RGLVertexType const types[],
	struct RGLVertexAttribLayoutDesc desc[])
{
	unsigned stride = 0;
	for(unsigned i = 0; i < attrCount; i++)
	{
		unsigned size = vertex_type_lut[types[i]].bytes;
		unsigned alignment = vertex_type_lut[types[i]].alignment;
		stride += alignment-1;
		stride &= ~(alignment-1);
		stride += size;
	}

	logint("vertex.size", stride);
	unsigned offset = 0;
	for(unsigned i = 0; i < attrCount; i++)
	{
		unsigned size = vertex_type_lut[types[i]].bytes;
		unsigned alignment = vertex_type_lut[types[i]].alignment;
		offset += alignment-1;
		offset &= ~(alignment-1);

		desc[i] = (struct RGLVertexAttribLayoutDesc) {
			.type = types[i],
			.stride = stride,
			.instanceDivisor = 0,
			.start = offset
		};

		logint("      .attr", i);
		logint("           .type", types[i]);
		logint("           .stride", stride);
		logint("           .start", offset);

		offset += size;
	}
}

u64 rgl_vertex_link_locations(
	u8 attrCount,
	u8 const attr_ids[],
	u32 links[],
	u32 const locations[])
{
	u64 attr_mask = 0;
	for(unsigned i = 0; i < attrCount; i++)
	{
		u32 location = locations[attr_ids[i]];
		attr_mask |= (u64)1 << location;
		links[i] = location;
	}
	return attr_mask;
}

void rgl_draw(
	enum GLPrimitive           primitive,
	u32                        start,
	u32                        count)
{
	if(RGL_IS_NULL(officially_active_vao)) panic("VAO NULL");
	rgl_internal_vertex_array_enact_layout(officially_active_vao, false, false);


	if(officially_active_vao.ptr->index_type != 0)
		glDrawElements(primitive, count, officially_active_vao.ptr->index_type, start);
	else
		glDrawArrays(primitive, start, count);
}

void rgl_draw_from(
	RGL_HANDLE(RGLVertexArray) handle,
	enum GLPrimitive           primitive,
	u32                        start,
	u32                        count)
{
	if(RGL_IS_NULL(handle)) panic("VAO NULL");
	rgl_internal_vertex_array_enact_layout(handle, false, false);

	if(handle.ptr->index_type != 0)
		glDrawElements(primitive, count, handle.ptr->index_type, start);
	else
		glDrawArrays(primitive, start, count);
}