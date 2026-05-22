#ifndef __opengl_shader_util_h_defined
#define __opengl_shader_util_h_defined

struct Uniform {
	char const * name;
	u32 id;
};

#define ONLY_NAME(type, name) name
#define MAKE_VERTEX_ATTR(type, name) type name
#define PASTER_HELPER(a, b) a##b
#define PASTE_EXPAND(a,b) PASTER_HELPER(a,b)
#define VERTEX_ATTR(shader, name) PASTE_EXPAND(shader##Attr,name)
#define UNIFORM_ID(shader, name) PASTE_EXPAND(shader##Uniform,name)

#define ATTR_LOCS(name) name ##_attribLocs
#define ATTR_NAMES(name) name##_attribNames
#define ATTR_COUNT(name) name##AttribCount
#define ATTR_IDS(name) name##Attrs
#define DECL_ATTR_LOCS(name) union name ## AttribLocs_t ATTR_LOCS(name) __attribute__((unused))

#define MAKE_VERTEX_ATTRS1(shader, a) \
enum { ATTR_COUNT(shader) = 1 }; \
static char const * const ATTR_NAMES(shader)[] = { #a }; \
enum shader##AttrID : u8 { VERTEX_ATTR(shader, a) }; \
extern union shader ## AttribLocs_t { u32 array[ATTR_COUNT(shader)]; \
	struct { u32 a; }; \
} ATTR_LOCS(shader)

#define MAKE_VERTEX_ATTRS2(shader, a, b) \
enum { ATTR_COUNT(shader) = 2 }; \
static char const * const ATTR_NAMES(shader)[] = { #a, #b }; \
enum shader##AttrID : u8 { VERTEX_ATTR(shader, a), VERTEX_ATTR(shader, b) }; \
extern union shader ## AttribLocs_t { u32 array[ATTR_COUNT(shader)]; \
	struct { u32 a, b; }; \
} ATTR_LOCS(shader)

#define MAKE_VERTEX_ATTRS3(shader, a, b, c) \
enum { ATTR_COUNT(shader) = 3 }; \
static char const * const ATTR_NAMES(shader)[] = { #a, #b, #c }; \
enum shader##AttrID : u8 { VERTEX_ATTR(shader, a), VERTEX_ATTR(shader, b), VERTEX_ATTR(shader, c) }; \
extern union shader ## AttribLocs_t { u32 array[ATTR_COUNT(shader)]; \
	struct { u32 a, b, c; }; \
} ATTR_LOCS(shader)

#define MAKE_VERTEX_ATTRS4(shader, a, b, c, d) \
enum { ATTR_COUNT(shader) = 4 }; \
static char const * const ATTR_NAMES(shader)[] = { #a, #b, #c, #d }; \
enum shader##AttrID : u8 { VERTEX_ATTR(shader, a), VERTEX_ATTR(shader, b), VERTEX_ATTR(shader, c), VERTEX_ATTR(shader, d) }; \
extern union shader ## AttribLocs_t { u32 array[ATTR_COUNT(shader)]; \
	struct { u32 a, b, c, d; }; \
} ATTR_LOCS(shader)

#define MAKE_VERTEX_ATTRS5(shader, a, b, c, d, e) \
enum { ATTR_COUNT(shader) = 5 }; \
static char const * const ATTR_NAMES(shader)[] = { #a, #b, #c, #d, #e }; \
enum shader##AttrID : u8 { VERTEX_ATTR(shader, a), VERTEX_ATTR(shader, b), VERTEX_ATTR(shader, c), VERTEX_ATTR(shader, d), VERTEX_ATTR(shader, e) }; \
extern union shader ## AttribLocs_t { u32 array[ATTR_COUNT(shader)]; \
	struct { u32 a, b, c, d, e; }; \
} ATTR_LOCS(shader)

#define MAKE_VERTEX_ATTRS6(shader, a, b, c, d, e, f) \
enum { ATTR_COUNT(shader) = 6 }; \
static char const * const ATTR_NAMES(shader)[] = { #a, #b, #c, #d, #e, #f }; \
enum shader##AttrID : u8 { VERTEX_ATTR(shader, a), VERTEX_ATTR(shader, b), VERTEX_ATTR(shader, c), VERTEX_ATTR(shader, d), VERTEX_ATTR(shader, e), VERTEX_ATTR(shader, f) }; \
extern union shader ## AttribLocs_t { u32 array[ATTR_COUNT(shader)]; \
	struct { u32 a, b, c, d, e, f; }; \
} ATTR_LOCS(shader)

#define MAKE_VERTEX_ATTRS7(shader, a, b, c, d, e, f, g) \
enum { ATTR_COUNT(shader) = 7 }; \
static char const * const ATTR_NAMES(shader)[] = { #a, #b, #c, #d, #e, #f, #g }; \
enum shader##AttrID : u8 { VERTEX_ATTR(shader, a), VERTEX_ATTR(shader, b), VERTEX_ATTR(shader, c), VERTEX_ATTR(shader, d), VERTEX_ATTR(shader, e), VERTEX_ATTR(shader, f), VERTEX_ATTR(shader, g) }; \
extern union shader ## AttribLocs_t { u32 array[ATTR_COUNT(shader)]; \
	struct { u32 a, b, c, d, e, f, g; }; \
} ATTR_LOCS(shader)




#define MAKE_VERTEX1(name, shader, a) struct name { \
	MAKE_VERTEX_ATTR a; \
}; \
enum { ATTR_COUNT(name) = 1 }; \
static enum shader##AttrID const name ## Attrs[] = { VERTEX_ATTR(shader, ONLY_NAME a) }

#define MAKE_VERTEX2(name, shader, a, b) struct name { \
	MAKE_VERTEX_ATTR a; \
	MAKE_VERTEX_ATTR b; \
}; \
enum { ATTR_COUNT(name) = 2 }; \
static enum shader##AttrID const name ## Attrs[] = { VERTEX_ATTR(shader, ONLY_NAME a), VERTEX_ATTR(shader, ONLY_NAME b) }

#define MAKE_VERTEX3(name, shader, a, b, c) struct name { \
	MAKE_VERTEX_ATTR a; \
	MAKE_VERTEX_ATTR b; \
	MAKE_VERTEX_ATTR c; \
}; \
enum { ATTR_COUNT(name) = 3 }; \
static enum shader##AttrID const name ## Attrs[] = { VERTEX_ATTR(shader, ONLY_NAME a), VERTEX_ATTR(shader, ONLY_NAME b), VERTEX_ATTR(shader, ONLY_NAME c) }

#define MAKE_VERTEX4(name, shader, a, b, c, d) struct name { \
	MAKE_VERTEX_ATTR a; \
	MAKE_VERTEX_ATTR b; \
	MAKE_VERTEX_ATTR c; \
	MAKE_VERTEX_ATTR d; \
}; \
enum { ATTR_COUNT(name) = 4 }; \
static enum shader##AttrID const name ## Attrs[] = { VERTEX_ATTR(shader, ONLY_NAME a), VERTEX_ATTR(shader, ONLY_NAME b), VERTEX_ATTR(shader, ONLY_NAME c), VERTEX_ATTR(shader, ONLY_NAME d) }

#define MAKE_VERTEX5(name, shader, a, b, c, d, e) struct name { \
	MAKE_VERTEX_ATTR a; \
	MAKE_VERTEX_ATTR b; \
	MAKE_VERTEX_ATTR c; \
	MAKE_VERTEX_ATTR d; \
	MAKE_VERTEX_ATTR e; \
}; \
enum { ATTR_COUNT(name) = 5 }; \
static u8 const name ## Attrs[] = { VERTEX_ATTR(shader, ONLY_NAME a), VERTEX_ATTR(shader, ONLY_NAME b), VERTEX_ATTR(shader, ONLY_NAME c), VERTEX_ATTR(shader, ONLY_NAME d), VERTEX_ATTR(shader, ONLY_NAME e) }

#define MAKE_VERTEX6(name, shader, a, b, c, d, e, f) struct name { \
	MAKE_VERTEX_ATTR a; \
	MAKE_VERTEX_ATTR b; \
	MAKE_VERTEX_ATTR c; \
	MAKE_VERTEX_ATTR d; \
	MAKE_VERTEX_ATTR e; \
	MAKE_VERTEX_ATTR f; \
}; \
enum { ATTR_COUNT(name) = 6 }; \
static enum shader##AttrID const name ## Attrs[] = { VERTEX_ATTR(shader, ONLY_NAME a), VERTEX_ATTR(shader, ONLY_NAME b), VERTEX_ATTR(shader, ONLY_NAME c), VERTEX_ATTR(shader, ONLY_NAME d), VERTEX_ATTR(shader, ONLY_NAME e), VERTEX_ATTR(shader, ONLY_NAME f) }

#define MAKE_VERTEX7(name, shader, a, b, c, d, e, f, g) struct name { \
	MAKE_VERTEX_ATTR a; \
	MAKE_VERTEX_ATTR b; \
	MAKE_VERTEX_ATTR c; \
	MAKE_VERTEX_ATTR d; \
	MAKE_VERTEX_ATTR e; \
	MAKE_VERTEX_ATTR f; \
	MAKE_VERTEX_ATTR g; \
}; \
enum { ATTR_COUNT(name) = 7 }; \
static enum shader##AttrID const name ## Attrs[] = { VERTEX_ATTR(shader, ONLY_NAME a), VERTEX_ATTR(shader, ONLY_NAME b), VERTEX_ATTR(shader, ONLY_NAME c), VERTEX_ATTR(shader, ONLY_NAME d), VERTEX_ATTR(shader, ONLY_NAME e), VERTEX_ATTR(shader, ONLY_NAME f), VERTEX_ATTR(shader, ONLY_NAME g) }


#define UNIFORM_LOCS(name) name ## _locs
#define DECL_UNIFORM_LOCS(name) union name ## _Locs_t UNIFORM_LOCS(name) __attribute__((unused))
#define UNIFORM_NAMES(name) name##_Names
#define UNIFORM_COUNT(name) name##_Count

#define UNIFORMS1(name, a) \
enum { UNIFORM_COUNT(name) = 1 }; \
static char const * const UNIFORM_NAMES(name)[] = { #a }; \
extern union name ## _Locs_t { u32 array[UNIFORM_COUNT(name)]; \
	struct { u32 a; }; \
} UNIFORM_LOCS(name); \
enum name##UniformID : u8 { UNIFORM_ID(name,a) }

#define UNIFORMS2(name, a, b) \
enum { UNIFORM_COUNT(name) = 2 }; \
static char const * const UNIFORM_NAMES(name)[] = { #a, #b }; \
extern union name ## _Locs_t { u32 array[UNIFORM_COUNT(name)]; \
	struct { u32 a, b; }; \
} UNIFORM_LOCS(name); \
enum name##UniformID : u8 { UNIFORM_ID(name,a), UNIFORM_ID(name,b) }

#define UNIFORMS3(name, a, b, c) \
enum { UNIFORM_COUNT(name) = 3 }; \
static char const * const UNIFORM_NAMES(name)[] = { #a, #b, #c }; \
extern union name ## _Locs_t { u32 array[UNIFORM_COUNT(name)]; \
	struct { u32 a, b, c; }; \
} UNIFORM_LOCS(name); \
enum name##UniformID : u8 { UNIFORM_ID(name,a), UNIFORM_ID(name,b), UNIFORM_ID(name,c) }

#define UNIFORMS4(name, a, b, c, d) \
enum { UNIFORM_COUNT(name) = 4 }; \
static char const * const UNIFORM_NAMES(name)[] = { #a, #b, #c, #d }; \
extern union name ## _Locs_t { u32 array[UNIFORM_COUNT(name)]; \
	struct { u32 a, b, c, d; }; \
} UNIFORM_LOCS(name); \
enum name##UniformID : u8 { UNIFORM_ID(name,a), UNIFORM_ID(name,b), UNIFORM_ID(name,c), UNIFORM_ID(name,d) }

#define UNIFORMS5(name, a, b, c, d, e) \
enum { UNIFORM_COUNT(name) = 5 }; \
static char const * const UNIFORM_NAMES(name)[] = { #a, #b, #c, #d, #e }; \
extern union name ## _Locs_t { u32 array[UNIFORM_COUNT(name)]; \
	struct { u32 a, b, c, d, e; }; \
} UNIFORM_LOCS(name); \
enum name##UniformID : u8 { UNIFORM_ID(name,a), UNIFORM_ID(name,b), UNIFORM_ID(name,c), UNIFORM_ID(name,d), UNIFORM_ID(name,e) }

#define UNIFORMS6(name, a, b, c, d, e, f) \
enum { UNIFORM_COUNT(name) = 6 }; \
static char const * const UNIFORM_NAMES(name)[] = { #a, #b, #c, #d, #e, #f }; \
extern union name ## _Locs_t { u32 array[UNIFORM_COUNT(name)]; \
	struct { u32 a, b, c, d, e, f; }; \
} UNIFORM_LOCS(name); \
enum name##UniformID : u8 { UNIFORM_ID(name,a), UNIFORM_ID(name,b), UNIFORM_ID(name,c), UNIFORM_ID(name,d), UNIFORM_ID(name,e), UNIFORM_ID(name,f) }

#endif