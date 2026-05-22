#ifndef __rgl_shader_util_h_defined
#define __rgl_shader_util_h_defined

#include "shader_util.h"
#include "rgl.h"
#include "rgl_vertex.h"

#define RGL_VERTEX_TYPE_ID(type, name) type
#define RGL_VERTEX_TUPLE(type, name) (VERTEX_DATA_TYPE(type), name)
#define RGL_VERTEX_TYPES(name) name##_types

#define RGL_MAKE_VERTEX1(name, shader, a) \
	MAKE_VERTEX1(name, shader, RGL_VERTEX_TUPLE a); \
	static enum RGLVertexType const name##_types[ATTR_COUNT(name)] = { \
		RGL_VERTEX_TYPE_ID a }

#define RGL_MAKE_VERTEX2(name, shader, a, b) \
	MAKE_VERTEX2(name, shader, \
		RGL_VERTEX_TUPLE a, RGL_VERTEX_TUPLE b); \
	static enum RGLVertexType const name##_types[ATTR_COUNT(name)] = { \
		RGL_VERTEX_TYPE_ID a, RGL_VERTEX_TYPE_ID b }

#define RGL_MAKE_VERTEX3(name, shader, a, b, c) \
	MAKE_VERTEX3(name, shader, \
		RGL_VERTEX_TUPLE a, RGL_VERTEX_TUPLE b, RGL_VERTEX_TUPLE c); \
	static enum RGLVertexType const name##_types[ATTR_COUNT(name)] = { \
		RGL_VERTEX_TYPE_ID a, RGL_VERTEX_TYPE_ID b, RGL_VERTEX_TYPE_ID c }

#define RGL_MAKE_VERTEX4(name, shader, a, b, c, d) \
	MAKE_VERTEX4(name, shader, \
		RGL_VERTEX_TUPLE a, RGL_VERTEX_TUPLE b, RGL_VERTEX_TUPLE c, RGL_VERTEX_TUPLE d); \
	static enum RGLVertexType const name##_types[ATTR_COUNT(name)] = { \
		RGL_VERTEX_TYPE_ID a, RGL_VERTEX_TYPE_ID b, RGL_VERTEX_TYPE_ID c, RGL_VERTEX_TYPE_ID d }


#define RGL_MAKE_VERTEX5(name, shader, a, b, c, d, e) \
	MAKE_VERTEX5(name, shader, \
		RGL_VERTEX_TUPLE a, RGL_VERTEX_TUPLE b, RGL_VERTEX_TUPLE c, RGL_VERTEX_TUPLE d, RGL_VERTEX_TUPLE e); \
	static enum RGLVertexType const name##_types[ATTR_COUNT(name)] = { \
		RGL_VERTEX_TYPE_ID a, RGL_VERTEX_TYPE_ID b, RGL_VERTEX_TYPE_ID c, RGL_VERTEX_TYPE_ID d, RGL_VERTEX_TYPE_ID e }

#define RGL_MAKE_VERTEX6(name, shader, a, b, c, d, e, f) \
	MAKE_VERTEX6(name, shader, \
		RGL_VERTEX_TUPLE a, RGL_VERTEX_TUPLE b, RGL_VERTEX_TUPLE c, RGL_VERTEX_TUPLE d, RGL_VERTEX_TUPLE e, RGL_VERTEX_TUPLE f); \
	static enum RGLVertexType const name##_types[ATTR_COUNT(name)] = { \
		RGL_VERTEX_TYPE_ID a, RGL_VERTEX_TYPE_ID b, RGL_VERTEX_TYPE_ID c, RGL_VERTEX_TYPE_ID d, RGL_VERTEX_TYPE_ID e, RGL_VERTEX_TYPE_ID f }

#define RGL_MAKE_VERTEX7(name, shader, a, b, c, d, e, f, g) \
	MAKE_VERTEX7(name, shader, \
		RGL_VERTEX_TUPLE a, RGL_VERTEX_TUPLE b, RGL_VERTEX_TUPLE c, RGL_VERTEX_TUPLE d, RGL_VERTEX_TUPLE e, RGL_VERTEX_TUPLE f, RGL_VERTEX_TUPLE g); \
	static enum RGLVertexType const name##_types[ATTR_COUNT(name)] = { \
		RGL_VERTEX_TYPE_ID a, RGL_VERTEX_TYPE_ID b, RGL_VERTEX_TYPE_ID c, RGL_VERTEX_TYPE_ID d, RGL_VERTEX_TYPE_ID e, RGL_VERTEX_TYPE_ID f, RGL_VERTEX_TYPE_ID g }

#endif