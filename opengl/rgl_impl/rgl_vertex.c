#include <rgl.h>
#include <webgl.h>
#include "handlepool.h"


// Buffer: data + vertex layout/types + geometric primitive
struct RGLBuffer {
	GLHandle vbo;

	enum GLPrimitive primitive;
	bool instanced;
	bool indexed;
	u32 primitives;
	u32 vertices;

	RGL_HANDLE(RGLVertexLayout) layout;
};

// Currently just a copy of the descriptor type, but we want to separate conceptually between internal and user-facing types.
struct RGLVertexLayout {
	u8 field_count;
	// up to field_count, the rest is ignored.
	struct RGLVertexAttribLayoutDesc fields[RGL_MAX_VERTEX_ATTRIBS];
};

// Binding: which fields of a buffer's vertex belong to which shader attribute.
struct RGLVertexBinding {
	// which fields of the buffer to use.
	RGLVertexAttribMask used_fields;
	// which locations to bind them to.
	RGLVertexAttribLoc  packed_locations[RGL_MAX_VERTEX_ATTRIBS];
};

// Vertex fetches are per shader, ideally per vertex shader, not just per shader program.
// This means we also want to have a way to properly link shaders and fetches. However, we cannot really have this on a type level easily. And so it might not make much sense to have it at all, especially since it complicates the happy case. Conceptual aesthetics are worthless if they are not practical.
// Having GL-style attribute slots might still be the best way to model it, as although it is ugly conceptually, it is highly practical and low-complexity. And by having multiple slots bound per buffer, changing the buffer all the attributes point to is simple.

struct RGLVertexFetch {
	GLHandle vao;

	enum GLType index_type;
	enum GLPrimitive primitive;

	RGLVertexAttribMask fallback_attributes; // which attributes NOT to source from buffers.
	u8 source_count; // how many sources we have.
	struct {
		RGL_HANDLE(RGLBuffer)        buffer;
		RGL_HANDLE(RGLVertexBinding) binding;
	} sources[RGL_MAX_VERTEX_ATTRIBS];

	struct RGL_fv4 fallbacks[RGL_MAX_VERTEX_ATTRIBS];
};

// We want a special path for setting up single-buffer vertex fetches, where one struct in one buffer specifies the entire vertex.
// Fallback attributes would also be part of the vertex fetch.

static struct HandlePool layouts = HP_INIT(struct RGLVertexLayout);
void rgl_new_vertex_layouts(
	u32                              count,
	RGL_HANDLE(RGLVertexLayout)      handles        [],
	struct RGLVertexLayoutDesc const opt_init_values[])
{
	handle_pool_alloc(&layouts, count, (void**)handles);

	if(opt_init_values)
		for(unsigned i = 0; i < count; i++)
			rgl_vertex_layout_configure(handles[i], opt_init_values[i]);
}

void rgl_vertex_layout_configure(
	RGL_HANDLE(RGLVertexLayout) handle,
	struct RGLVertexLayoutDesc value)
{
	if(RGL_IS_NULL(handle)) panic("handle NULL");

	auto this = handle.ptr;

	if(!value.field_count
	|| value.field_count > RGL_MAX_VERTEX_ATTRIBS)
		panic("invalid field count");

	this->field_count = value.field_count;
	for(unsigned i = 0; i < value.field_count; i++)
		this->fields[i] = value.fields[i];
}

static struct HandlePool bindings = HP_INIT(struct RGLVertexBinding);
void rgl_new_vertex_bindings(
	u32                               count,
	RGL_HANDLE(RGLVertexBinding)      handles        [],
	struct RGLVertexBindingDesc const opt_init_values[])
{
	handle_pool_alloc(&bindings, count, (void**)handles);

	if(opt_init_values)
		for(unsigned i = 0; i < count; i++)
			rgl_vertex_binding_configure(handles[i], opt_init_values[i]);
}
void rgl_vertex_binding_configure(
	RGL_HANDLE(RGLVertexBinding) handles,
	struct RGLVertexBindingDesc  value)
{
	RGLVertexAttribMask mask = value.used_fields;
	if(!mask) panic("Empty binding");

	handles.ptr->used_fields = mask;

	for(unsigned i = 0; i < _PopcountU64(mask); i++)
		handles.ptr->packed_locations[i] = value.packed_locations[i];
}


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

	if(opt_init_values)
		for(unsigned i = 0; i < count; i++)
			rgl_buffer_configure(handles[i], opt_init_values[i]);
}
void rgl_buffer_configure(
	RGL_HANDLE(RGLBuffer)  handle,
	struct RGLBufferParams value)
{
	auto buffer = handle.ptr;
	buffer->layout = value.layout;
	buffer->primitive = value.primitive;
	buffer->indexed = false;
}

static GLenum current_array_vbo_binding = 0;
void rgl_buffer_upload(
	RGL_HANDLE(RGLBuffer) handle,
	GLsize size,
	void const * data,
	enum GLPrimitive primitive,
	enum GLBufferUsage usage)
{
	if(RGL_IS_NULL(handle)) panic("buffer is NULL");
	auto this = handle.ptr;
	if(RGL_IS_NULL(this->layout)) panic("buffer not configured");

	if(!this->vbo) panic("this should never happen");

	if(primitive != this->primitive) panic("wrong primitive type");

	if(current_array_vbo_binding != this->vbo)
	{
		current_array_vbo_binding = this->vbo;
		glBindBuffer(GL_ARRAY_BUFFER, this->vbo);
	}

/*
	logint("glBufferData.type", GL_ARRAY_BUFFER);
	logint("            .size", size);
	logint("            .data", (u32)data);
	logint("            .usage", usage);
*/
	glBufferData(GL_ARRAY_BUFFER, size, data, usage);
}

static CACHELINED struct {
	u8 dim;
	enum GLType type;
	bool normalise;
} const vertex_type_lut[] __attribute__((unused)) = {
	[RGL_VXT_U8S]  = {1, GL_UNSIGNED_BYTE, false},
	[RGL_VXT_U8S2] = {2, GL_UNSIGNED_BYTE, false},
	[RGL_VXT_U8S3] = {3, GL_UNSIGNED_BYTE, false},
	[RGL_VXT_U8S4] = {4, GL_UNSIGNED_BYTE, false},

	[RGL_VXT_U8N]  = {1, GL_UNSIGNED_BYTE, true},
	[RGL_VXT_U8N2] = {2, GL_UNSIGNED_BYTE, true},
	[RGL_VXT_U8N3] = {3, GL_UNSIGNED_BYTE, true},
	[RGL_VXT_U8N4] = {4, GL_UNSIGNED_BYTE, true},

	[RGL_VXT_I8S]  = {1, GL_BYTE, false},
	[RGL_VXT_I8S2] = {2, GL_BYTE, false},
	[RGL_VXT_I8S3] = {3, GL_BYTE, false},
	[RGL_VXT_I8S4] = {4, GL_BYTE, false},

	[RGL_VXT_I8N]  = {1, GL_BYTE, true},
	[RGL_VXT_I8N2] = {2, GL_BYTE, true},
	[RGL_VXT_I8N3] = {3, GL_BYTE, true},
	[RGL_VXT_I8N4] = {4, GL_BYTE, true},


	[RGL_VXT_U16S]  = {1, GL_UNSIGNED_SHORT, false},
	[RGL_VXT_U16S2] = {2, GL_UNSIGNED_SHORT, false},
	[RGL_VXT_U16S3] = {3, GL_UNSIGNED_SHORT, false},
	[RGL_VXT_U16S4] = {4, GL_UNSIGNED_SHORT, false},

	[RGL_VXT_U16N]  = {1, GL_UNSIGNED_SHORT, true},
	[RGL_VXT_U16N2] = {2, GL_UNSIGNED_SHORT, true},
	[RGL_VXT_U16N3] = {3, GL_UNSIGNED_SHORT, true},
	[RGL_VXT_U16N4] = {4, GL_UNSIGNED_SHORT, true},

	[RGL_VXT_I16S]  = {1, GL_SHORT, false},
	[RGL_VXT_I16S2] = {2, GL_SHORT, false},
	[RGL_VXT_I16S3] = {3, GL_SHORT, false},
	[RGL_VXT_I16S4] = {4, GL_SHORT, false},

	[RGL_VXT_I16N]  = {1, GL_SHORT, true},
	[RGL_VXT_I16N2] = {2, GL_SHORT, true},
	[RGL_VXT_I16N3] = {3, GL_SHORT, true},
	[RGL_VXT_I16N4] = {4, GL_SHORT, true},

	[RGL_VXT_F]     = {1, GL_FLOAT, false},
	[RGL_VXT_F2]    = {2, GL_FLOAT, false},
	[RGL_VXT_F3]    = {3, GL_FLOAT, false},
	[RGL_VXT_F4]    = {4, GL_FLOAT, false},

	[RGL2_VXT_I32S] = {1, GL_INT, false},
	[RGL2_VXT_U32S] = {1, GL_UNSIGNED_INT, false},

	[RGL2_VXT_I2101010SR4] = {4, GL_INT_2_10_10_10_REV,          false},
	[RGL2_VXT_I2101010NR4] = {4, GL_INT_2_10_10_10_REV,          true},
	[RGL2_VXT_U2101010SR4] = {4, GL_UNSIGNED_INT_2_10_10_10_REV, false},
	[RGL2_VXT_U2101010NR4] = {4, GL_UNSIGNED_INT_2_10_10_10_REV, true},

	[RGL2_VXT_H]  = {1, GL_HALF_FLOAT, false},
	[RGL2_VXT_H2] = {2, GL_HALF_FLOAT, false},
	[RGL2_VXT_H3] = {3, GL_HALF_FLOAT, false},
	[RGL2_VXT_H4] = {4, GL_HALF_FLOAT, false}
};


static GLHandle active_vao = 0;
static GLHandle active_array_buffer = 0;
static RGL_HANDLE(RGLVertexFetch) officially_active_vao = {};
static RGL_HANDLE(RGLVertexFetch) inofficially_active_vao = {};

static struct HandlePool vertex_fetches = HP_INIT(struct RGLVertexFetch);
void rgl_new_vertex_fetches(
	u32                             count,
	RGL_HANDLE(RGLVertexFetch)      handles[],
	struct RGLVertexFetchDesc const opt_init_values[])
{
	handle_pool_alloc(&vertex_fetches, count, (void**)handles);

	if(opt_init_values)
		for(unsigned i = 0; i < count; i++)
			rgl_vertex_fetch_configure(handles[i], opt_init_values[i]);
}

void rgl_internal_vertex_array_enact_layout(
	RGL_HANDLE(RGLVertexFetch) handle,
	bool official,
	bool refresh)
{
	(void) handle;
	(void) official;
	(void) refresh;
	auto this = handle.ptr;

	if(official) officially_active_vao = handle;
	if(!refresh && handle.ptr == inofficially_active_vao.ptr) return;

	inofficially_active_vao = handle;
	GLHandle vao = handle.ptr->vao;
	if(active_vao != vao) { /*glBindVertexArrayObject(vao);*/ active_vao = vao; }


	// go over bindings.
	u64 used_locations = 0;

	for(unsigned i = 0; i < this->source_count; i++)
	{
		auto buffer = this->sources[i].buffer.ptr; if(!buffer) panic("buffer NULL");
		auto binding = this->sources[i].binding.ptr; if(!binding) panic("binding NULL");
		GLHandle vbo = buffer->vbo;
		auto layout = buffer->layout.ptr; if(!layout) panic("Buffer's layout NULL");


		if(active_array_buffer != vbo)
			{ glBindBuffer(GL_ARRAY_BUFFER, vbo); active_array_buffer = vbo; }

		auto mask = binding->used_fields;
		for(unsigned packed_i = 0; mask; packed_i++)
		{
			auto field_i = _First1PosU64(mask); mask ^= _Flag64(field_i);
			auto location = binding->packed_locations[packed_i];
			auto field = &layout->fields[field_i];

			auto vertex_type = &vertex_type_lut[field->type];
			if(this->fallback_attributes & _Flag64(location))
				continue;

			if(used_locations & _Flag64(location))
				panic("location specified multiple times");
			used_locations |= _Flag64(location);

			glVertexAttribPointer(
				location,
				vertex_type->dim,
				vertex_type->type,
				vertex_type->normalise,
				field->stride,
				field->start);
			glEnableVertexAttribArray(location);
		}
	}

	auto mask = this->fallback_attributes;
	for(unsigned packed_i = 0; mask; packed_i++)
	{
		auto location = _First1PosU64(mask); mask ^= _Flag64(location);
		auto attr = &this->fallbacks[packed_i];
		glVertexAttrib4f(location, attr->x, attr->y, attr->z, attr->w);
		glDisableVertexAttribArray(location);
	}

	for(auto mask = ~(this->fallback_attributes | used_locations) & (_Flag64(RGL_MAX_VERTEX_ATTRIBS)-1); mask;)
	{
		auto location = _First1PosU64(mask); mask ^= _Flag64(location);
		glDisableVertexAttribArray(location);
	}

#if 0
	if(!handle.ptr->ibo)
	{
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
	} else {
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, handle.ptr->ibo);
	}
#else
		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
#endif
}

void rgl_vertex_fetch_configure(
	RGL_HANDLE(RGLVertexFetch) handle,
	struct RGLVertexFetchDesc  value)
{
	auto this = handle.ptr;

	this->index_type = value.index_type;
	this->primitive = value.primitive;

	this->fallback_attributes = value.fallback_attributes;

	if(value.source_count > RGL_MAX_VERTEX_ATTRIBS) panic("too many sources");
	this->source_count = value.source_count;

	for(unsigned i = 0; i < this->source_count; i++)
	{
		this->sources[i].buffer = value.sources[i].buffer;
		this->sources[i].binding = value.sources[i].binding;

		auto buffer = value.sources[i].buffer.ptr;
		if(!buffer) panic("buffer is NULL");

		if(buffer->primitive != this->primitive)
			panic("mismatched primitive between buffer and vertex fetch");
		if(buffer->indexed != (this->index_type != 0))
			panic("mismatched indexing mode between buffer and vertex fetch");
	}

	for(unsigned i = 0; i < _PopcountU64(value.fallback_attributes); i++)
		this->fallbacks[i] = value.fallbacks[i];
}

#if 0
void rgl_vertex_array_configure_layout(
	RGL_HANDLE(RGLVertexFetch)          handle,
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
#endif

void rgl_vertex_describe(
	u8 attrCount,
	enum RGLVertexType         const types[],
	u8                         const offsets[],
	u8                               size,
	struct RGLVertexAttribLayoutDesc desc[])
{
	for(unsigned i = 0; i < attrCount; i++)
	{
		desc[i] = (struct RGLVertexAttribLayoutDesc) {
			.type = types[i],
			.stride = size,
			.start = offsets[i]
		};
	}
}

void rgl_vertex_link_locations(
	u8 attrCount,
	u8 const attr_ids[],
	struct RGLVertexBindingDesc * desc,
	u32 const locations[])
{
	u64 attr_mask = 0;
	for(unsigned i = 0; i < attrCount; i++)
	{
		u32 location = locations[attr_ids[i]];
		attr_mask |= _Flag64(location);
		desc->packed_locations[i] = location;
	}
	desc->used_fields = attr_mask;
}

void rgl_draw(
	u32              start,
	u32              count)
{
	if(RGL_IS_NULL(officially_active_vao)) panic("VAO NULL");
	rgl_internal_vertex_array_enact_layout(officially_active_vao, false, false);

	auto primitive = officially_active_vao.ptr->primitive;

	if(officially_active_vao.ptr->index_type != 0)
		glDrawElements(primitive, count, officially_active_vao.ptr->index_type, start);
	else
		glDrawArrays(primitive, start, count);
}

void rgl_draw_from(
	RGL_HANDLE(RGLVertexFetch) handle,
	u32                        start,
	u32                        count)
{
	if(RGL_IS_NULL(handle)) panic("VAO NULL");
	rgl_internal_vertex_array_enact_layout(handle, false, false);

	auto primitive = handle.ptr->primitive;

	if(primitive != handle.ptr->primitive)
		panic("primitive does not match the VertexFetch's configured value");

	(void) primitive;
	(void) start;
	(void) count;

	if(handle.ptr->index_type != 0)
		glDrawElements(primitive, count, handle.ptr->index_type, start);
	else
		glDrawArrays(primitive, start, count);
}