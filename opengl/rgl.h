#ifndef __rgl_h_defined
#define __rgl_h_defined

#include "webgl.h"

#define RGL_MAKE_HANDLE(type) struct type##_RGL_HANDLE { struct type * ptr; }
#define RGL_HANDLE(type) struct type##_RGL_HANDLE
#define RGL_NULL(type) (RGL_HANDLE(type)) { }
#define RGL_IS_NULL(handle) (handle.ptr == NULL)
#define RGL_EXISTS(handle) (handle.ptr != NULL)

// GPU resource / handle types
struct RGLShader;               RGL_MAKE_HANDLE(RGLShader);
struct RGLShaderProgram;        RGL_MAKE_HANDLE(RGLShaderProgram);
struct RGLTexture;              RGL_MAKE_HANDLE(RGLTexture);
struct RGLBuffer;               RGL_MAKE_HANDLE(RGLBuffer);
struct RGLBlendState;           RGL_MAKE_HANDLE(RGLBlendState);
struct RGLAlphaToCoverageState; RGL_MAKE_HANDLE(RGLAlphaToCoverageState);
struct RGLRasteriserState;      RGL_MAKE_HANDLE(RGLRasteriserState);
struct RGLPipelineState;        RGL_MAKE_HANDLE(RGLPipelineState);
struct RGLVertexFetch;          RGL_MAKE_HANDLE(RGLVertexFetch);
struct RGLVertexBinding;        RGL_MAKE_HANDLE(RGLVertexBinding);
struct RGLVertexLayout;         RGL_MAKE_HANDLE(RGLVertexLayout);

// Application-side / concrete types.
struct RGLBufferParams {
	RGL_HANDLE(RGLVertexLayout) layout;
	enum GLPrimitive primitive;
};

// Textures
#include "rgl_texture.h"
// Texture creation and destruction
void rgl_new_textures(
	u32 count,
	RGL_HANDLE(RGLTexture) handles[],
	struct RGLTextureParams const opt_init_values[]);
void rgl_delete_textures(
	u32 count,
	RGL_HANDLE(RGLTexture) const handles[]);
// pixel management
void rgl_texture_upload(
	RGL_HANDLE(RGLTexture) texture,
	enum GLPixelFormat format,
	u16 width, u16 height,
	enum GLPixelType storage,
	u8 mip_levels,
	void const * const mip_pixels[]);
void rgl_texture_generate_mipmaps(
	RGL_HANDLE(RGLTexture) texture);
void rgl_texture_upload_layer(
	RGL_HANDLE(RGLTexture) texture,
	u8 level,
	enum GLPixelFormat format,
	enum GLPixelType storage,
	void const * mip_pixels);
// reconfiguration
enum { RGL_ALL_TEXTURE_FIELDS = 0xffff };
void rgl_texture_reconfigure(
	RGL_HANDLE(RGLTexture) texture,
	struct RGLTextureParams parameters,
	u64 fields_to_update);
// activating a texture: this might either set a uniform or bind to a new texture unit, or both. But this way, we no longer have texture units in the API. We could even have something like that for bindless textures, where it either ends up in a default vertex attribute, or in a uniform. And then for true bindless, we can also put it into vertex attributes.
void rgl_texture_sampler_uniform_set(
	u32 sampler_uniform_loc,
	RGL_HANDLE(RGLTexture) texture);


// Buffers
// Buffer creation and destruction
void rgl_new_buffers(
	u32                          count,
	RGL_HANDLE(RGLBuffer)        handles[],
	struct RGLBufferParams const opt_init_values[]);
void rgl_buffer_configure(RGL_HANDLE(RGLBuffer) handle, struct RGLBufferParams value);
void rgl_delete_buffers(u32 count, RGL_HANDLE(RGLBuffer) const handles[]);

	// actually slow on webgl1 because it has to zero out the memory or something. Only really makes sense for multiple partial uploads or something?
void rgl_vertex_buffer_alloc(
	RGL_HANDLE(RGLBuffer) buffer,
	GLsize size,
	enum GLPrimitive primitive,
	RGL_HANDLE(RGLVertexLayout) layout, // I think we may want to burn layout into a buffer instead. Or to change it via a separate command, and then the buffer gets invalidated. This way, uploading new data into dynamic / stream buffers does not need any checks, and the pipeline does not have to check whether it needs to reconfigure its VAO. Although, this is actually a problem even when pointing to another buffer, which might have a different layout. So we would want one VAO per buffer, and then simply select a new VAO when rendering from another buffer. The vertex fetch is only complete when paired with a buffer's layout. This means a buffer that is already bound to a fetch should not get modified. We would need a detach operation and a completeness check. Actually, we can simply forbid the binding of incomplete objects. The user is responsible for managing completeness and detachment. That way, the API only needs to check during configuration, and then all draw calls can assume that everything is always properly set up already.
	enum GLBufferUsage usage);
void rgl_buffer_upload(
	RGL_HANDLE(RGLBuffer) buffer,
	GLsize size,
	void const * data,
	enum GLPrimitive primitive,
	enum GLBufferUsage usage);
void rgl_buffer_upload_range(
	RGL_HANDLE(RGLBuffer) buffer,
	GLsize start,
	GLsize size,
	void const * data,
	enum GLBufferUsage usage);

// Vertex arrays
#include "rgl_vertex.h"

void rgl_new_vertex_layouts(
	u32                              count,
	RGL_HANDLE(RGLVertexLayout)      handles        [],
	struct RGLVertexLayoutDesc const opt_init_values[]);
void rgl_vertex_layout_configure(
	RGL_HANDLE(RGLVertexLayout) handle,
	struct RGLVertexLayoutDesc value);

void rgl_new_vertex_bindings(
	u32                               count,
	RGL_HANDLE(RGLVertexBinding)      handles        [],
	struct RGLVertexBindingDesc const opt_init_values[]);
void rgl_vertex_binding_configure(
	RGL_HANDLE(RGLVertexBinding) handles,
	struct RGLVertexBindingDesc  value);

struct RGLVertexFetchDesc {
	enum GLType index_type; // 0 for not indexed.
	enum GLPrimitive primitive;

	RGLVertexAttribMask fallback_attributes; // which attributes NOT to source from buffers.
	u8 source_count; // how many sources we have.
	struct {
		RGL_HANDLE(RGLBuffer)        buffer;
		RGL_HANDLE(RGLVertexBinding) binding;
	} sources[RGL_MAX_VERTEX_ATTRIBS];

	struct RGL_fv4 fallbacks[RGL_MAX_VERTEX_ATTRIBS];
};

void rgl_new_vertex_fetches(
	u32                             count,
	RGL_HANDLE(RGLVertexFetch)      handles[],
	struct RGLVertexFetchDesc const opt_init_values[]);
void rgl_vertex_fetch_configure(
	RGL_HANDLE(RGLVertexFetch) handle,
	struct RGLVertexFetchDesc  value);
void rgl_delete_vertex_fetches(
	u32 count, RGL_HANDLE(RGLVertexFetch) const handles[]);

// Draw calls
void rgl_draw(
	u32              start,
	u32              count);

void rgl_multidraw(
	u32              drawCount,
	enum GLPrimitive primitive,
	u32 const        start    [],
	u32 const        count    []);

void rgl_draw_instanced(
	u32              instances,
	enum GLPrimitive primitive,
	u32              start,
	u32              count);

void rgl_multidraw_instanced(
	u32              instances,
	u32              drawCount,
	enum GLPrimitive primitive,
	u32 const        start    [],
	u32 const        count    []);

void rgl_draw_from(
	RGL_HANDLE(RGLVertexFetch) handle,
	u32                        start,
	u32                        count);

void rgl_multidraw_from(
	RGL_HANDLE(RGLVertexFetch) handle,
	u32                        drawCount,
	enum GLPrimitive           primitive,
	u32 const                  start    [],
	u32 const                  count    []);

void rgl_draw_instanced_from(
	RGL_HANDLE(RGLVertexFetch) handle,
	u32                        instances,
	enum GLPrimitive           primitive,
	u32                        start,
	u32                        count);

void rgl_multidraw_instanced_from(
	RGL_HANDLE(RGLVertexFetch) handle,
	u32                        instances,
	u32                        drawCount,
	enum GLPrimitive           primitive,
	u32 const                  start    [],
	u32 const                  count    []);

// Rasteriser

enum CullMode : u8 {
	RGL_CULL_FRONT_FACE = 1<<0,
	RGL_CULL_BACK_FACE  = 1<<1
};
enum PolygonMode : u8 {
	RGL_POLYGON_FILL,
	RGL_POLYGON_WIREFRAME
};
enum WindingOrder : u8 {
	RGL_WINDING_ORDER_COUNTER_CLOCKWISE,
	RGL_WINDING_ORDER_CLOCKWISE
};

enum RGLAlphaMode : u8 {
	RGL_SOLID,
	RGL_BLEND,
	RGL_ALPHA_TO_COVERAGE
};

enum RGLDepthTest : u8 {
	RGL_DEPTH_DISABLED,
	RGL_DEPTH_ALWAYS,
	RGL_DEPTH_NEVER,
	RGL_DEPTH_LT,
	RGL_DEPTH_LE,
	RGL_DEPTH_EQ,
	RGL_DEPTH_NE,
	RGL_DEPTH_GE,
	RGL_DEPTH_GT
};

struct RGLRasteriserConfig {
	enum CullMode cullMode;
	enum PolygonMode polygonMode;
	enum WindingOrder windingOrder;
	enum RGLAlphaMode alpha_mode;
	enum RGLDepthTest depth_test;
};

static struct RGLRasteriserConfig const RGL_DEFAULT_RASTER_CONFIG = {
	.cullMode = RGL_CULL_BACK_FACE,
	.polygonMode = RGL_POLYGON_FILL,
	.windingOrder = RGL_WINDING_ORDER_CLOCKWISE,
	.alpha_mode = RGL_SOLID,
	.depth_test = RGL_DEPTH_LT
};

void rgl_new_rasterisers(u32 count, RGL_HANDLE(RGLRasteriserState) handles[], struct RGLRasteriserConfig const opt_init_values[]);
void rgl_delete_rasterisers(u32 count, RGL_HANDLE(RGLRasteriserState) const handles[]);
void rgl_rasteriser_configure(
	RGL_HANDLE(RGLRasteriserState) handle,
	struct RGLRasteriserConfig     config);

// Blending
enum RGLBlendFactor : u8 {
	RGL_BLEND_FACTOR_0 = 0,
	RGL_BLEND_FACTOR_1 = 1,

	RGL_BLEND_FACTOR_SRC_COLOUR,
	RGL_BLEND_FACTOR_INV_SRC_COLOUR,

	RGL_BLEND_FACTOR_SRC_ALPHA,
	RGL_BLEND_FACTOR_INV_SRC_ALPHA,
	RGL_BLEND_FACTOR_SAT_SRC_ALPHA,

	RGL_BLEND_FACTOR_DST_COLOUR,
	RGL_BLEND_FACTOR_INV_DST_COLOUR,

	RGL_BLEND_FACTOR_DST_ALPHA,
	RGL_BLEND_FACTOR_INV_DST_ALPHA,

	RGL_BLEND_FACTOR_CONSTANT_COLOUR,
	RGL_BLEND_FACTOR_INV_CONSTANT_COLOUR,

	RGL_BLEND_FACTOR_CONSTANT_ALPHA,
	RGL_BLEND_FACTOR_INV_CONSTANT_ALPHA
};
enum RGLBlendFunc : u8 {
	RGL_BLEND_FUNC_ADD,
	RGL_BLEND_FUNC_SUBTRACT,
	RGL_BLEND_FUNC_REVERSE_SUBTRACT
};

struct RGLBlendConfig {
		union {
			struct {
	enum RGLBlendFactor factor_src_colour, factor_src_alpha;
	enum RGLBlendFactor factor_dst_colour, factor_dst_alpha;
			};
			u32 blend_factor_packed;
		};
		union {
			struct {
	enum RGLBlendFunc   func_colour,       func_alpha;
			};
			u16 blend_func_packed;
		};
		union {
	struct RGL_u16v4    constant;
			u64 constant_packed;
		};
};

static struct RGLBlendConfig const RGL_DEFAULT_BLEND_CONFIG = {
	.factor_src_colour = RGL_BLEND_FACTOR_SRC_ALPHA,
	.factor_src_alpha  = RGL_BLEND_FACTOR_SRC_ALPHA,
	.factor_dst_colour = RGL_BLEND_FACTOR_INV_SRC_ALPHA,
	.factor_dst_alpha  = RGL_BLEND_FACTOR_INV_SRC_ALPHA,
	.func_colour       = RGL_BLEND_FUNC_ADD,
	.func_alpha        = RGL_BLEND_FUNC_ADD,
	.constant          = {}
};
void rgl_new_blend_states(
	u32                         count,
	RGL_HANDLE(RGLBlendState)   handles        [],
	struct RGLBlendConfig const opt_init_values[]);
void rgl_delete_blend_states(u32 count, RGL_HANDLE(RGLBlendState) const handles[]);
void rgl_blend_state_configure(
	RGL_HANDLE(RGLBlendState) handle,
	struct RGLBlendConfig     config);

// Alpha to coverage sampling
struct RGLAlphaToCoverageConfig {
	// coverage mask that samples can occupy: if negative, invert.
	// Range from -256 to 256 (incl.).
	i16 occupy_mask;
};
static struct RGLAlphaToCoverageConfig RGL_DEFAULT_ALPHA_TO_COVERAGE_CONFIG = {
	.occupy_mask = 256 // 100%, not inverted
};
enum RGLAlphaModeFieldFlags : u8 {
	RGL_BLEND_COLOUR_FUNC       = 0001,
	RGL_BLEND_SRC_COLOUR_FACTOR = 0002,
	RGL_BLEND_DST_COLOUR_FACTOR = 0004,
	RGL_BLEND_ALPHA_FUNC        = 0010,
	RGL_BLEND_SRC_ALPHA_FACTOR  = 0020,
	RGL_BLEND_DST_ALPHA_FACTOR  = 0040,
	RGL_BLEND_CONSTANT          = 0100,
	RGL_COVERAGE_MASK           = 0200,
	RGL_ALL_ALPHA_MODE_FIELDS   = 0377
};

void rgl_new_alpha_to_coverage_states(
	u32                                   count,
	RGL_HANDLE(RGLAlphaToCoverageState)   handles[],
	struct RGLAlphaToCoverageConfig const opt_init_values[]);
void rgl_delete_alpha_to_coverage_states(
	u32                                 count,
	RGL_HANDLE(RGLAlphaToCoverageState) const handles[]);
void rgl_alpha_to_coverage_state_configure(
	RGL_HANDLE(RGLAlphaToCoverageState) handle,
	struct RGLAlphaToCoverageConfig     config);

// For up to 16 attributes, control the baking by doing flag << attr * ATTR_SHIFT.
enum RGLVertexFetchFieldFlags : u64 {
	RGL_BAKE_VERTEX_FETCH_PATTERN    = 0x01,
	RGL_BAKE_VERTEX_FETCH_BUFFER     = 0x02,
	RGL_BAKE_VERTEX_FETCH_STATUS     = 0x04,
	RGL_BAKE_VERTEX_FETCH_FALLBACKS  = 0x08,

	RGL_BAKE_VERTEX_FETCH_ALL_FLAGS  = 0x0f,

	RGL_BAKE_VERTEX_FETCH_ATTR_SHIFT = 4,
	RGL_BAKE_VERTEX_FETCH_ALL_ATTRS  = 0x1111111111111111 // ALL_ATTRS * (Flag1|Flag2)
};

enum RGLPipelineFieldFlags : u8 {
	RGL_PROGRAM                 = 0x01,
	RGL_VERTEX_FETCH            = 0x02,
	RGL_RASTERISER_STATE        = 0x04,
	RGL_ALPHA_MODE              = 0x08,
	RGL_BLEND_STATE             = 0x10,
	RGL_ALPHA_TO_COVERAGE_STATE = 0x20,
	RGL_ALL_PIPELINE_FIELDS     = 0x3f
};

// Pipeline
struct RGLPipelineConfig {
	enum RGLPipelineFieldFlags          bake_control;
	RGL_HANDLE(RGLShaderProgram)        program;
	RGL_HANDLE(RGLVertexFetch)          vertex_fetch;
	RGL_HANDLE(RGLRasteriserState)      rasteriser;
	RGL_HANDLE(RGLBlendState)           blend_state;
	RGL_HANDLE(RGLAlphaToCoverageState) alpha_to_coverage_state;
};

void rgl_new_pipelines(
	u32                            count,
	RGL_HANDLE(RGLPipelineState)   handles        [],
	struct RGLPipelineConfig const opt_init_values[]);
void rgl_delete_pipelines(u32 count, RGL_HANDLE(RGLPipelineState) const handles[]);
void rgl_pipeline_configure(
	RGL_HANDLE(RGLPipelineState) handle,
	struct RGLPipelineConfig     config);
void rgl_use_pipeline(RGL_HANDLE(RGLPipelineState) handle);

// Shaders
void rgl_new_shader_programs(u32 count, RGL_HANDLE(RGLShaderProgram) handles[]);
void rgl_delete_shader_programs(u32 count, RGL_HANDLE(RGLShaderProgram) const handles[]);
void rgl_shader_program_compile_vertex_fragment_program_from_glsl(
	RGL_HANDLE(RGLShaderProgram) handle,
	char const vertex_shader  [], u32 vertex_length,
	char const fragment_shader[], u32 fragment_length,
	u32               attr_count,
	char const* const attr_names[],
	u32               attr_locs [],
	u32               uniform_count,
	char const* const uniform_names[],
	u32               uniform_locs [],
	u64 sampler_locations);

// Render passes

// Render flow
void rgl_start_frame( // needs to be redesigned. We want clearing to be optional, but on tile-based GPUs, we want to always clear if possible, as that speeds up rendering, and we also want to have render buffer invalidation afterwards. Though I'm not sure where to handle this. Is it per-frame or a permanent global setting? Is it at the start or end of the frame?
	bool intend_to_keep_output,
	bool intend_to_clear,
	struct RGL_fv4 clear_colour,
	float clear_depth);
void rgl_end_frame(bool discard_output);

#endif