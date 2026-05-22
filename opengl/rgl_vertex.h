#ifndef __rgl_vertex_h_defined
#define __rgl_vertex_h_defined

struct RGL_u8v2 { u8 x, y; };
struct RGL_u8v3 { u8 x, y, z; };
struct RGL_u8v4 { u8 x, y, z, w; };

struct RGL_i8v2 { i8 x, y; };
struct RGL_i8v3 { i8 x, y, z; };
struct RGL_i8v4 { i8 x, y, z, w; };

struct RGL_u16v2 { u16 x, y; };
struct RGL_u16v3 { u16 x, y, z; };
struct RGL_u16v4 { u16 x, y, z, w; };

struct RGL_i16v2 { i16 x, y; };
struct RGL_i16v3 { i16 x, y, z; };
struct RGL_i16v4 { i16 x, y, z, w; };

struct RGL_fv2 { float x, y; };
struct RGL_fv3 { float x, y, z; };
struct RGL_fv4 { float x, y, z, w; };


// Up to 64 vertex formats, currently using 42.
enum RGLVertexType : u8 {
	RGL_VXT_U8S,
	RGL_VXT_U8S2,
	RGL_VXT_U8S3,
	RGL_VXT_U8S4, RGL_VXT_U8S4_U32 = RGL_VXT_U8S4,

	RGL_VXT_U8N,
	RGL_VXT_U8N2,
	RGL_VXT_U8N3,
	RGL_VXT_U8N4, RGL_VXT_U8N4_U32 = RGL_VXT_U8N4,

	RGL_VXT_I8S,
	RGL_VXT_I8S2,
	RGL_VXT_I8S3,
	RGL_VXT_I8S4,

	RGL_VXT_I8N,
	RGL_VXT_I8N2,
	RGL_VXT_I8N3,
	RGL_VXT_I8N4,

	RGL_VXT_U16S,
	RGL_VXT_U16S2,
	RGL_VXT_U16S3,
	RGL_VXT_U16S4,

	RGL_VXT_U16N,
	RGL_VXT_U16N2,
	RGL_VXT_U16N3,
	RGL_VXT_U16N4,

	RGL_VXT_I16S,
	RGL_VXT_I16S2,
	RGL_VXT_I16S3,
	RGL_VXT_I16S4,

	RGL_VXT_I16N,
	RGL_VXT_I16N2,
	RGL_VXT_I16N3,
	RGL_VXT_I16N4,

	RGL_VXT_F,
	RGL_VXT_F2,
	RGL_VXT_F3,
	RGL_VXT_F4,

	RGL2_I32S,
	RGL2_U32S,

	RGL2_I2101010SR4,
	RGL2_I2101010NR4,
	RGL2_U2101010SR4,
	RGL2_U2101010NR4,

	RGL2_H,
	RGL2_H2,
	RGL2_H3,
	RGL2_H4
};

typedef u8 RGL_VXT_U8S_t;
typedef struct RGL_u8v2 RGL_VXT_U8S2_t;
typedef struct RGL_u8v3 RGL_VXT_U8S3_t;
typedef struct RGL_u8v4 RGL_VXT_U8S4_t;
typedef u32 RGL_VXT_U8S4_U32_t;

typedef u8 RGL_VXT_U8N_t;
typedef struct RGL_u8v2 RGL_VXT_U8N2_t;
typedef struct RGL_u8v3 RGL_VXT_U8N3_t;
typedef struct RGL_u8v4 RGL_VXT_U8N4_t;
typedef u32 RGL_VXT_U8N4_U32_t;

typedef i8 RGL_VXT_I8S_t;
typedef struct RGL_i8v2 RGL_VXT_I8S2_t;
typedef struct RGL_i8v3 RGL_VXT_I8S3_t;
typedef struct RGL_i8v4 RGL_VXT_I8S4_t;

typedef i8 RGL_VXT_I8N_t;
typedef struct RGL_i8v2 RGL_VXT_I8N2_t;
typedef struct RGL_i8v3 RGL_VXT_I8N3_t;
typedef struct RGL_i8v4 RGL_VXT_I8N4_t;


typedef u16 RGL_VXT_U16N_t;
typedef struct RGL_u16v2 RGL_VXT_U16N2_t;
typedef struct RGL_u16v3 RGL_VXT_U16N3_t;
typedef struct RGL_u16v4 RGL_VXT_U16N4_t;

typedef i16 RGL_VXT_I16S_t;
typedef struct RGL_i16v2 RGL_VXT_I16S2_t;
typedef struct RGL_i16v3 RGL_VXT_I16S3_t;
typedef struct RGL_i16v4 RGL_VXT_I16S4_t;

typedef i16 RGL_VXT_I16N_t;
typedef struct RGL_i16v2 RGL_VXT_I16N2_t;
typedef struct RGL_i16v3 RGL_VXT_I16N3_t;
typedef struct RGL_i16v4 RGL_VXT_I16N4_t;

typedef float RGL_VXT_F_t;
typedef struct RGL_fv2 RGL_VXT_F2_t;
typedef struct RGL_fv3 RGL_VXT_F3_t;
typedef struct RGL_fv4 RGL_VXT_F4_t;

typedef u16 RGL_VXT_U16S_t;
typedef struct RGL_u16v2 RGL_VXT_U16S2_t;
typedef struct RGL_u16v3 RGL_VXT_U16S3_t;
typedef struct RGL_u16v4 RGL_VXT_U16S4_t;

typedef i32 RGL2_I32S_t;
typedef i32 RGL2_U32S_t;

typedef u32 RGL2_I2101010SR4_t;
typedef u32 RGL2_I2101010NR4_t;
typedef u32 RGL2_U2101010SR4_t;
typedef u32 RGL2_U2101010NR4_t;

typedef u16 RGL2_H_t;
typedef struct RGL_u16v2 RGL2_H2_t;
typedef struct RGL_u16v3 RGL2_H3_t;
typedef struct RGL_u16v4 RGL2_H4_t;

#define VERTEX_DATA_TYPE(enum) enum##_t
#define VERTEX_DATA_SIZE(enum) sizeof(enum##_t)

enum RGL_VXT_FLAGS: u64 {
	RGL_VXT_NORMALISED_FLAGS =
		((u64)1 << RGL_VXT_U8N)  |
		((u64)1 << RGL_VXT_U8N2) |
		((u64)1 << RGL_VXT_U8N3) |
		((u64)1 << RGL_VXT_U8N4) |
		((u64)1 << RGL_VXT_U16N)  |
		((u64)1 << RGL_VXT_U16N2) |
		((u64)1 << RGL_VXT_U16N3) |
		((u64)1 << RGL_VXT_U16N4) |
		((u64)1 << RGL2_I2101010NR4) |
		((u64)1 << RGL2_U2101010NR4)
};


struct RGLVertexAttribLayoutDesc {
	enum RGLVertexType type;
	u8 stride;
	u32 instanceDivisor;
	u64 start;
};

struct RGLVertexAttribPointer {
	RGL_HANDLE(RGLBuffer)             buffer; // if null, uses fallback value.
		union {
	RGL_HANDLE(RGLVertexAttribLayout) layout;
	struct RGL_fv4                    fallback;
		};
};

void rgl_vertex_describe(
	u8 attrCount,
	enum RGLVertexType const types[],
	struct RGLVertexAttribLayoutDesc desc[]);
// Returns the shader attr mask.
u64 rgl_vertex_link_locations(
	u8 shaderAttrCount,
	u8 const attr_ids[],
	u32 links[],
	u32 const locations[]);

#define RGL_VERTEX_DESCRIBE(vertex, desc) \
	rgl_vertex_describe(ATTR_COUNT(vertex), RGL_VERTEX_TYPES(vertex), desc)
#define RGL_VERTEX_LINK_LOCATIONS(vertex, shader, links) \
	rgl_vertex_link_locations(ATTR_COUNT(vertex), ATTR_IDS(vertex), links, ATTR_LOCS(shader).array)

static inline void rgl_vertex_configure_pointers(
	u64                                     shaderAttrMask,
	struct RGLVertexAttribPointer           ptrs[/*shader*/],
	u8                                      vertexAttrCount,
	RGL_HANDLE(RGLVertexAttribLayout) const desc_handles[/*vertex*/],
	u32                               const link_locations[/*vertex*/])
{
	// clear all the attributes, just to make sure.
	for(unsigned i = 0; i < _PopcountU64(shaderAttrMask); i++)
		ptrs[i] = (struct RGLVertexAttribPointer) {};

	// set the 
	for(unsigned i = 0; i < vertexAttrCount; i++)
	{
		// packed in shader-attr space.
		u32 attr = link_locations[i];
		u8 packed_attr = _PopcountU64(shaderAttrMask & (((u64)1 << attr) -1));
		ptrs[packed_attr] = (struct RGLVertexAttribPointer) {
			.layout = desc_handles[i],
			.buffer = RGL_NULL(RGLBuffer)
		};
	}
}
#endif