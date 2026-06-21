#ifndef __webgl_h_defined
#define __webgl_h_defined

typedef i32 GLint, GLsizei;
typedef u32 GLuint, GLenum, GLHandle, GLsize;

////////////////////////////////////////////////////////////////////////////////
// Internal WebGL constants taken from: ////////////////////////////////////////
// https://developer.mozilla.org/en-US/docs/Web/API/WebGL_API/Constants. ///////
////////////////////////////////////////////////////////////////////////////////

IMPORT bool WEBGL_IS_V2();

enum GLType: GLenum
{
	GL_BYTE           = 0x1400,
	GL_UNSIGNED_BYTE  = 0x1401,
	GL_SHORT          = 0x1402,
	GL_UNSIGNED_SHORT = 0x1403,
	GL_INT            = 0x1404,
	GL_UNSIGNED_INT   = 0x1405,
	GL_FLOAT          = 0x1406,
	// WebGL 2 packed vertex types.
	GL_UNSIGNED_INT_2_10_10_10_REV = 0x8368,
	GL_INT_2_10_10_10_REV          = 0x8D9F,
	GL_HALF_FLOAT                  = 0x140B
};

enum GLPrimitive: GLenum
{
	GL_POINTS         = 0x0000,
	GL_LINES          = 0x0001,
	GL_LINE_LOOP      = 0x0002,
	GL_LINE_STRIP     = 0x0003,
	GL_TRIANGLES      = 0x0004,
	GL_TRIANGLE_STRIP = 0x0005,
	GL_TRIANGLE_FAN   = 0x0006
};

enum GLBufferUsage: GLenum
{
	GL_STATIC_DRAW  = 0x88e4,
	GL_STREAM_DRAW  = 0x88e0,
	GL_DYNAMIC_DRAW = 0x88e8
};

enum GLBufferType: GLenum
{
	// GLES 2 / WebGL 1
	GL_ARRAY_BUFFER              = 0x8892,
	GL_ELEMENT_ARRAY_BUFFER      = 0x8893,
	// GLES 3 / WebGL 2
	GL_PIXEL_PACK_BUFFER         = 0x88EB,
	GL_PIXEL_UNPACK_BUFFER       = 0x88EC,
	GL_COPY_READ_BUFFER          = 0x8f36,
	GL_COPY_WRITE_BUFFER         = 0x8f37,
	GL_TRANSFORM_FEEDBACK_BUFFER = 0x8c8e,
	GL_UNIFORM_BUFFER            = 0x8a11
};


enum GLClearBits: GLenum
{
	GL_DEPTH_BUFFER_BIT   = 0x00000100,
	GL_STENCIL_BUFFER_BIT = 0x00000400,
	GL_COLOR_BUFFER_BIT   = 0x00004000
};

enum GLTextureFilter: GLenum
{
	GL_NEAREST                     = 0x2600,
	GL_LINEAR                      = 0x2601,
	GL_NEAREST_MIPMAP_NEAREST      = 0x2700,
	GL_LINEAR_MIPMAP_NEAREST       = 0x2701,
	GL_NEAREST_MIPMAP_LINEAR       = 0x2702,
	GL_LINEAR_MIPMAP_LINEAR        = 0x2703,
};
enum GLTextureParam: GLenum {
	GL_TEXTURE_MAG_FILTER          = 0x2800,
	GL_TEXTURE_MIN_FILTER          = 0x2801,
	GL_TEXTURE_WRAP_S              = 0x2802,
	GL_TEXTURE_WRAP_T              = 0x2803,
	GL_TEXTURE_BASE_LEVEL          = 0x813C,
	GL_TEXTURE_MAX_LEVEL           = 0x813D
};

enum GLTexture: GLenum
{
	GL_TEXTURE_2D                  = 0x0DE1,
	//GL_TEXTURE                     = 0x1702, // ???
	GL_TEXTURE_CUBE_MAP            = 0x8513,
	GL_TEXTURE_BINDING_CUBE_MAP    = 0x8514,
	GL_TEXTURE_CUBE_MAP_POSITIVE_X = 0x8515,
	GL_TEXTURE_CUBE_MAP_NEGATIVE_X = 0x8516,
	GL_TEXTURE_CUBE_MAP_POSITIVE_Y = 0x8517,
	GL_TEXTURE_CUBE_MAP_NEGATIVE_Y = 0x8518,
	GL_TEXTURE_CUBE_MAP_POSITIVE_Z = 0x8519,
	GL_TEXTURE_CUBE_MAP_NEGATIVE_Z = 0x851A,
	GL_MAX_CUBE_MAP_TEXTURE_SIZE   = 0x851C,
	GL_TEXTURE0                    = 0x84C0,
	GL_ACTIVE_TEXTURE              = 0x84E0,
};

enum GLTextureMode: GLenum {
	GL_REPEAT                      = 0x2901,
	GL_CLAMP_TO_EDGE               = 0x812F,
	GL_MIRRORED_REPEAT             = 0x8370
};

enum GLPixelFormat : GLenum {
	GL_DEPTH_COMPONENT = 0x1902,
	GL_ALPHA           = 0x1906,
	GL_RGB             = 0x1907,
	GL_RGBA            = 0x1908,
	GL_LUMINANCE       = 0x1909,
	GL_LUMINANCE_ALPHA = 0x100a
};

enum GLPixelType : GLenum {
	PF_GL_UNSIGNED_BYTE          = 0x1401,
	PF_GL_UNSIGNED_SHORT_4_4_4_4 = 0x8033,
	PF_GL_UNSIGNED_SHORT_5_5_5_1 = 0x8034,
	PF_GL_UNSIGNED_SHORT_5_6_5   = 0x8363
};

// glEnable/Disable
enum GLFeature : GLenum
{
	GL_BLEND = 0x0BE2,
	GL_DEPTH_TEST = 0x0B71,
	GL_CULL_FACE = 0x0B44,
	GL_SCISSOR_TEST = 0x0C11,
	GL_STENCIL_TEST = 0x0B90,
	GL_SAMPLE_ALPHA_TO_COVERAGE = 0x809e
};

enum GLBlendFunc : GLenum
{
	GL_ZERO = 0,
	GL_ONE = 1,
	GL_SRC_COLOR = 0x0300,
	GL_ONE_MINUS_SRC_COLOR = 0x0301,
	GL_SRC_ALPHA = 0x0302,
	GL_ONE_MINUS_SRC_ALPHA = 0x0303,
	GL_DST_ALPHA = 0x0304,
	GL_ONE_MINUS_DST_ALPHA = 0x0305,
	GL_DST_COLOR = 0x0306,
	GL_ONE_MINUS_DST_COLOR = 0x0307,
	GL_SRC_ALPHA_SATURATE = 0x0308,
	GL_CONSTANT_COLOR = 0x8001,
	GL_ONE_MINUS_CONSTANT_COLOR = 0x8002,
	GL_CONSTANT_ALPHA = 0x8003,
	GL_ONE_MINUS_CONSTANT_ALPHA = 0x8004
};

enum GLBlendEquation : GLenum
{
	GL_FUNC_ADD = 0x8006,
	GL_FUNC_SUBTRACT = 0x800A,
	GL_FUNC_REVERSE_SUBTRACT = 0x800B
};

enum GLDepthOrStencilFunc : GLenum
{
	GL_NEVER    = 0x0200,
	GL_LESS     = 0x0201,
	GL_EQUAL    = 0x0202,
	GL_LEQUAL   = 0x0203,
	GL_GREATER  = 0x0204,
	GL_NOTEQUAL = 0x0205,
	GL_GEQUAL   = 0x0206,
	GL_ALWAYS   = 0x0207
};

enum GLFace {
	GL_FRONT          = 0x0404,
	GL_BACK           = 0x0405,
	GL_FRONT_AND_BACK = 0x0408
};

enum GLPolygonMode {
	GL_LINE = 0x1b01,
	GL_FILL = 0x1b02
};

enum GLWindingOrder {
	GL_CW  = 0x0900,
	GL_CCW = 0x0901
};

struct GLVertexTypeDesc {
	char const * name;
	i8 size; // positive: component size. negative: overall / packed size.
	u8 dimension; // number of components.
	bool scaled;
};


struct GLVertexAttribute
{
	bool enabled;

	GLHandle buffer;
	GLenum type;
	u32 start;
	u32 stride;
	u32 divisor;
};

struct GLVertexArrayObject
{
	GLHandle id;

	GLHandle elementBuffer;
	struct GLVertexAttribute attributes[8];
};

// Fallback attribute values are global state, and not part of the vertex array objects.
struct GLFallbackAttribute
{
	float values[4];
	bool dirty;
};

struct GLTextureUnit
{
	GLHandle texture2D;
	GLHandle cubeMap;
};

// The GL state machine. This can be used for debugging and for reducing the number of API calls in case bindless calls are not supported. In release, all the non-performance oriented parts can be omitted.
struct GLState
{
	GLHandle activeArrayBuffer; // Currently bound array buffer.
	u32 activeTextureUnit;
	struct GLTextureUnit textureUnits[8];

	struct GLVertexArrayObject * vaos;
	u16 vao_count;
	u16 vao_capacity;

	struct GLVertexBufferObject * vbos;
	u16 vbo_count;
	u16 vbo_capacity;

	struct GLVertexArrayObject vao0; // The GLES 2 default VAO.
	struct GLFallbackAttribute fallbackAttributes[32];
};

struct Vec4f {
	alignas(16) // align properly to make it SIMD-compatible.
	float x, y, z, w;
};

// Native OpenGL matrix formats. WebGL 1 forbids passing matrices in transposed format, so we also only use the native OpenGL memory layout.
union GLMatrix4f {
	alignas(64)
	float floats[16];
	struct {
		struct Vec4f x_axis;
		struct Vec4f y_axis;
		struct Vec4f z_axis;
		union {
			struct Vec4f origin;
			struct Vec4f divide;
		};
	};
};

struct GLMatrix3f
{
	float x_axis[3];
	float y_axis[3];
	float z_axis[3];
};

struct GLMatrix2f
{
	alignas(16)
	float x_axis[2];
	float y_axis[2];
};


IMPORT void glColorMask(bool, bool, bool, bool);
IMPORT void glClearColor(float r, float g, float b, float a);
IMPORT void glClear(GLenum);
IMPORT void glViewport(i32 x, i32 y, u32 w, u32 h);
IMPORT void glScissor(GLint x, GLint y, GLsizei w, GLsizei h);
IMPORT void glCreateBuffers(GLHandle * handles, u32 count);
IMPORT void glFinish();
IMPORT void glFlush();

IMPORT GLHandle glCompileShaderProgram(
	char const * vertex_src, u32 vertex_len,
	char const * fragment_src, u32 fragment_len,
	char const * const * vertex_attrs, u32 * vertex_attr_locs, u32 vertex_attr_count,
	char const * const * uniforms, u32 * uniform_locs, u32 uniform_count);
IMPORT void glUseProgram(GLHandle);

IMPORT void glVertexAttrib1f(u8, float);
IMPORT void glVertexAttrib2f(u8, float, float);
IMPORT void glVertexAttrib3f(u8, float, float, float);
IMPORT void glVertexAttrib4f(u8, float, float, float, float);

IMPORT void glEnable(enum GLFeature);
IMPORT void glDisable(enum GLFeature);
IMPORT bool glIsEnabled(enum GLFeature);

IMPORT void glFrontFace(enum GLWindingOrder);
IMPORT void glCullFace(enum GLFace);
IMPORT void glPolygonMode(enum GLFace, enum GLPolygonMode);

IMPORT void glDepthFunc(enum GLDepthOrStencilFunc);
IMPORT void glStencilFunc(enum GLDepthOrStencilFunc);

IMPORT void glBlendFunc(enum GLBlendFunc, enum GLBlendFunc);
IMPORT void glBlendFuncSeparate(
	enum GLBlendFunc, enum GLBlendFunc,
	enum GLBlendFunc, enum GLBlendFunc);
IMPORT void glBlendEquation(enum GLBlendEquation);
IMPORT void glBlendEquationSeparate(enum GLBlendEquation, enum GLBlendEquation);
IMPORT void glBlendColor(float, float, float, float);

IMPORT void glSampleCoverage(float, bool);

IMPORT void glEnableVertexAttribArray(GLuint);
IMPORT void glDisableVertexAttribArray(GLuint);
IMPORT void glVertexAttribPointer(GLuint index, GLint dimension, GLenum type, bool normalise, GLsizei stride, GLsize start);

IMPORT void glGenBuffers(int n, GLHandle * buffers);
IMPORT void glDeleteBuffers(int n, GLHandle * buffers);
IMPORT void glBindBuffer(enum GLBufferType binding, GLHandle buffer);
IMPORT void glBufferData(enum GLBufferType binding, GLsize size, void const * data, enum GLBufferUsage usage);
IMPORT void glAllocBufferData(enum GLBufferType, GLsize, enum GLBufferUsage usage);

// We assume bindless buffer calls are available, but if they are not, we emit bind calls. For that fallback, we offer two functions, one that does the binding, and one that does not. The calling code has to track the binding, and assume that it did bind.
IMPORT void glNamedBufferData_bind(
	GLenum target,
	GLHandle buffer,
	i32 size,
	void const * data,
	enum GLBufferUsage usage);
IMPORT void glNamedBufferData_nobind(
	GLenum target,
	GLHandle buffer,
	i32 size,
	void const * data,
	enum GLBufferUsage usage);

IMPORT void glDrawArrays(
	enum GLPrimitive primitive,
	u32 start,
	u32 count);
IMPORT void glDrawElements(
	enum GLPrimitive primitive,
	u32 count,
	enum GLType index_type,
	GLsize indices_start);

IMPORT void glMultiDrawArrays(
	enum GLPrimitive primitive,
	u32 * starts,
	u32 * counts,
	u32 count);
IMPORT void glMultiDrawElements(
	enum GLPrimitive primitive,
	u32 * counts,
	enum GLType index_type,
	u32 * starts,
	u32 count);

IMPORT void glDrawArraysInstanced(
	enum GLPrimitive primitive,
	u32 start,
	u32 count,
	u32 instances);
IMPORT void glDrawElementsInstanced(
	enum GLPrimitive primitive,
	u32 count,
	enum GLType index_type,
	u32 start,
	u32 instances);

IMPORT void glMultiDrawArraysInstanced(
	enum GLPrimitive primitive,
	u32 * starts,
	u32 * counts,
	u32 * instances,
	u32 count);
IMPORT void glMultiDrawElementsInstanced(
	enum GLPrimitive primitive,
	u32 * counts,
	enum GLType index_type,
	u32 * starts,
	u32 * instances,
	u32 count);


IMPORT void glGenTextures(u32 count, GLHandle * handles);
IMPORT void glActiveTexture(GLenum texture);
IMPORT void glBindTexture(GLenum texture, GLHandle);
IMPORT void glTexImage2D(
	enum GLTexture target,
	u32 level,
	enum GLPixelFormat internal_format,
	u32 width,
	u32 height,
	u32 border,
	enum GLPixelFormat format,
	enum GLPixelType type,
	void const * data);
IMPORT void glGenerateMipmap(GLenum texture);


IMPORT void glUniform1i(u32 slot, i32 value);
IMPORT void glUniform1iv(u32 slot, i32 const * value);
IMPORT void glUniform2i(u32 slot, i32 v0, i32 v1);
IMPORT void glUniform2iv(u32 slot, i32 const * value);
IMPORT void glUniform3i(u32 slot, i32 v0, i32 v1, i32 v2);
IMPORT void glUniform3iv(u32 slot, i32 const * value);
IMPORT void glUniform4i(u32 slot, i32 v0, i32 v1, i32 v2, i32 v3);
IMPORT void glUniform4iv(u32 slot, i32 const * value);

IMPORT void glUniform1f(u32 slot, float value);
IMPORT void glUniform1fv(u32 slot, float const * value);
IMPORT void glUniform2f(u32 slot, float v0, float v1);
IMPORT void glUniform2fv(u32 slot, float const * value);
IMPORT void glUniform3f(u32 slot, float v0, float v1, float v2);
IMPORT void glUniform3fv(u32 slot, float const * value);
IMPORT void glUniform4f(u32 slot, float v0, float v1, float v2, float v3);
IMPORT void glUniform4fv(u32 slot, float const * value);

IMPORT void glUniformMatrix2fv(u32 slot, struct GLMatrix2f const *);
IMPORT void glUniformMatrix3fv(u32 slot, struct GLMatrix3f const *);
IMPORT void glUniformMatrix4fv(u32 slot, union GLMatrix4f const *);

IMPORT void glTexParameteri(enum GLTexture target, GLenum name, GLint value);

#endif