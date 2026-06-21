#ifndef __rgl_shader_util_h_defined
#define __rgl_shader_util_h_defined

#include "shader_util.h"
#include "rgl.h"
#include "rgl_vertex.h"

#define RGL_VERTEX_TYPE_ID(type, name) type
#define RGL_VERTEX_TUPLE(type, name) (VERTEX_DATA_TYPE(type), name)
#define RGL_VERTEX_TYPES(name) name##_types
#define RGL_VERTEX_LAYOUT(name) name##_Layout

#define RGL_HELPER_VERTEX_LAYOUT(name, field) { \
	.type = RGL_VERTEX_TYPE_ID field, .stride = sizeof(struct name), \
	.start = _Offsetof(struct name, ONLY_NAME field) \
}

#define RGL_MAKE_VERTEX1(name, shader, a) \
	MAKE_VERTEX1(name, shader, RGL_VERTEX_TUPLE a); \
	static struct RGLVertexLayoutDesc const name##_Layout \
	__attribute__((unused)) = { \
		.field_count = ATTR_COUNT(name), \
		.fields = { \
		RGL_HELPER_VERTEX_LAYOUT(name, a) \
		} \
	}

#define RGL_MAKE_VERTEX2(name, shader, a, b) \
	MAKE_VERTEX2(name, shader, \
		RGL_VERTEX_TUPLE a, RGL_VERTEX_TUPLE b); \
	static struct RGLVertexLayoutDesc const name##_Layout \
	__attribute__((unused)) = { \
		.field_count = ATTR_COUNT(name), \
		.fields = { \
		RGL_HELPER_VERTEX_LAYOUT(name, a), RGL_HELPER_VERTEX_LAYOUT(name, b) \
		} \
	}

#define RGL_MAKE_VERTEX3(name, shader, a, b, c) \
	MAKE_VERTEX3(name, shader, \
		RGL_VERTEX_TUPLE a, RGL_VERTEX_TUPLE b, RGL_VERTEX_TUPLE c); \
	static struct RGLVertexLayoutDesc const name##_Layout \
	__attribute__((unused)) = { \
		.field_count = ATTR_COUNT(name), \
		.fields = { \
		RGL_HELPER_VERTEX_LAYOUT(name, a), RGL_HELPER_VERTEX_LAYOUT(name, b), RGL_HELPER_VERTEX_LAYOUT(name, c) \
		} \
	}

#define RGL_MAKE_VERTEX4(name, shader, a, b, c, d) \
	MAKE_VERTEX4(name, shader, \
		RGL_VERTEX_TUPLE a, RGL_VERTEX_TUPLE b, RGL_VERTEX_TUPLE c, RGL_VERTEX_TUPLE d); \
	static struct RGLVertexLayoutDesc const name##_Layout \
	__attribute__((unused)) = { \
		.field_count = ATTR_COUNT(name), \
		.fields = { \
		RGL_HELPER_VERTEX_LAYOUT(name, a), RGL_HELPER_VERTEX_LAYOUT(name, b), RGL_HELPER_VERTEX_LAYOUT(name, c), RGL_HELPER_VERTEX_LAYOUT(name, d) \
		} \
	}


#define RGL_MAKE_VERTEX5(name, shader, a, b, c, d, e) \
	MAKE_VERTEX5(name, shader, \
		RGL_VERTEX_TUPLE a, RGL_VERTEX_TUPLE b, RGL_VERTEX_TUPLE c, RGL_VERTEX_TUPLE d, RGL_VERTEX_TUPLE e); \
	static struct RGLVertexLayoutDesc const name##_Layout \
	__attribute__((unused)) = { \
		.field_count = ATTR_COUNT(name), \
		.fields = { \
		RGL_HELPER_VERTEX_LAYOUT(name, a), RGL_HELPER_VERTEX_LAYOUT(name, b), RGL_HELPER_VERTEX_LAYOUT(name, c), RGL_HELPER_VERTEX_LAYOUT(name, d), RGL_HELPER_VERTEX_LAYOUT(name, e) \
		} \
	}

#define RGL_MAKE_VERTEX6(name, shader, a, b, c, d, e, f) \
	MAKE_VERTEX6(name, shader, \
		RGL_VERTEX_TUPLE a, RGL_VERTEX_TUPLE b, RGL_VERTEX_TUPLE c, RGL_VERTEX_TUPLE d, RGL_VERTEX_TUPLE e, RGL_VERTEX_TUPLE f); \
	static struct RGLVertexLayoutDesc const name##_Layout \
	__attribute__((unused))  = { \
		.field_count = ATTR_COUNT(name), \
		.fields = { \
		RGL_HELPER_VERTEX_LAYOUT(name, a), RGL_HELPER_VERTEX_LAYOUT(name, b), RGL_HELPER_VERTEX_LAYOUT(name, c), RGL_HELPER_VERTEX_LAYOUT(name, d), RGL_HELPER_VERTEX_LAYOUT(name, e), RGL_HELPER_VERTEX_LAYOUT(name, f) \
		} \
	}

#define RGL_MAKE_VERTEX7(name, shader, a, b, c, d, e, f, g) \
	MAKE_VERTEX7(name, shader, \
		RGL_VERTEX_TUPLE a, RGL_VERTEX_TUPLE b, RGL_VERTEX_TUPLE c, RGL_VERTEX_TUPLE d, RGL_VERTEX_TUPLE e, RGL_VERTEX_TUPLE f, RGL_VERTEX_TUPLE g); \
	static struct RGLVertexLayoutDesc const name##_Layout \
	__attribute__((unused))  = { \
		.field_count = ATTR_COUNT(name), \
		.fields = { \
		RGL_HELPER_VERTEX_LAYOUT(name, a), RGL_HELPER_VERTEX_LAYOUT(name, b), RGL_HELPER_VERTEX_LAYOUT(name, c), RGL_HELPER_VERTEX_LAYOUT(name, d), RGL_HELPER_VERTEX_LAYOUT(name, e), RGL_HELPER_VERTEX_LAYOUT(name, f), RGL_HELPER_VERTEX_LAYOUT(name, g) \
		} \
	}

#endif