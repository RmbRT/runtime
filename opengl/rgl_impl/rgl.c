#include <rgl.h>
#include <webgl.h>
#include "handlepool.h"
#include "texture.h"

struct ShaderTextureBinding {
	RGL_HANDLE(RGLTexture) bound_texture;
	u8                     bound_to_slots; // to track duplicates.
	u8                     texture_unit; // the uniform value & texture location.
	u8                     uniform_location; // not strictly necessary
};
struct RGLShaderProgram
{
	GLHandle handle;
	u64 sampler_locations;
	u64 texture_units_used;
	u8 sampler_slots_used;
	struct ShaderTextureBinding sampler_slots[8];
};
static struct HandlePool shader_programs = HP_INIT(struct RGLShaderProgram);
void rgl_new_shader_programs(u32 count, RGL_HANDLE(RGLShaderProgram) handles[])
{
	handle_pool_alloc(&shader_programs, count, (void**)handles);
}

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
	u64 sampler_locations)
{
	handle.ptr->handle = glCompileShaderProgram(
		vertex_shader, vertex_length,
		fragment_shader, fragment_length,
		attr_names,    attr_locs,    attr_count,
		uniform_names, uniform_locs, uniform_count);

	u64 translated_sampler_locations = 0;
	for(unsigned i = 0; i < uniform_count; i++)
	{
		if(((u64)1<<i) & sampler_locations)
		{
			if(i >= 64) panic("sampler uniforms can only be within the first 64 uniforms!");
			translated_sampler_locations |= (u64)1 << uniform_locs[i];
		}
	}
	if(_PopcountU64(translated_sampler_locations) > 8)
		panic("Currently only supporting up to 8 sampler uniforms per shader!");
	handle.ptr->sampler_locations = translated_sampler_locations;
	handle.ptr->texture_units_used = 0;
	handle.ptr->sampler_slots_used = 0;
}

static RGL_HANDLE(RGLShaderProgram) current_program = {};
static void enact_program(struct RGLShaderProgram * program)
{
	if(program == current_program.ptr) return;

	glUseProgram(program->handle);

	for(u8 i = 0; i < 8; i++)
		if(program->sampler_slots_used & ((u64)1<<i))
		{
			rgl_texture_sampler_uniform_set(
				program->sampler_slots[i].uniform_location,
				program->sampler_slots[i].bound_texture);
		}

	current_program.ptr = program;
}
void rgl_texture_sampler_uniform_set(
	u32 sampler_uniform_loc,
	RGL_HANDLE(RGLTexture) texture)
{
	auto tex = texture.ptr;

	auto prog = current_program.ptr;
	u64 loc_mask = prog->sampler_locations;
	u8 sampler_slot = _PopcountBeforeU64(loc_mask, sampler_uniform_loc);

	// What do we want here?
	// we want to ensure correctness first: all active textures need to be bound to a texture unit simultaneously.
	// efficiency: 1) eliminate re-setting the uniform value if it is already correct. 2) if the texture is already bound somewhere, do not bind it again, reuse the slot. 3) when switching to a different shader, the texture units should still mostly remain untouched if possible.
	// But fundamentally, we want separate the texture unit management from the shaders. The texture unit code should look at the currently bound shader and try not to evict any of its textures.

	auto pslot = &prog->sampler_slots[sampler_slot];
	u64 blocked_texture_units = prog->texture_units_used; // in case we need to bind the texture, protect currently used samplers.

	// Did this sampler slot already have a texture bound to it?
	if(prog->sampler_slots_used & _Flag64(sampler_slot))
	{
		// If we are already bound at the intended slot, we are done.
		if(pslot->bound_texture.ptr == texture.ptr)
		{
			// check whether the texture is still bound to that slot:
			return;
		}

		u64 new_bound_to_slots = pslot->bound_to_slots;
		new_bound_to_slots &= ~_Flag64(sampler_slot);
		u64 bound_to_slots_iter = new_bound_to_slots;

		// If the texture is only bound to a single sampler, we allow it to be replaced.
		if(_PopcountU64(pslot->bound_to_slots) == 1)
		{
			// Assume it will be replaced.
			prog->texture_units_used &= ~_Flag64(pslot->texture_unit);
			blocked_texture_units = prog->texture_units_used;
		}
		else // else, remove the slot from duplicate tracking.
			for(
				unsigned i = _First1PosU64(bound_to_slots_iter);
				bound_to_slots_iter != 0;
				i = _First1PosU64(bound_to_slots_iter), bound_to_slots_iter &= ~_Flag64(i))
			{
				prog->sampler_slots[i].bound_to_slots = new_bound_to_slots;
			}
	}

	u64 bound_to_slots = _Flag64(sampler_slot);

	u8 texture_unit;
	if(!tex->bindings) // if texture is not bound anywhere, bind it.
		texture_unit = rgl_internal_bind_texture(tex, blocked_texture_units);
	else
	{
		texture_unit = _First1PosU64(tex->bindings);
		// is this texture already in use in another slot? Find its locations, and update the occupancy.
		if(prog->texture_units_used & ((u64)1<<texture_unit))
		{
			u32 already_bound_at = _Countof(prog->sampler_slots);
			for(unsigned i = 0; i < _Countof(prog->sampler_slots); i++)
				if(prog->sampler_slots[i].bound_texture.ptr == texture.ptr)
				{
					already_bound_at = i;
					break;
				}
			if(already_bound_at == _Countof(prog->sampler_slots))
			{
				logint("texture id", tex->id);
				logint("texture unit", texture_unit);
				logint("prog->texture_units_used", prog->texture_units_used);
				logint("already_bound_at", already_bound_at);
				panic("failed to find texture, but it is marked as already used");
			}
			u64 old_bound_mask = prog->sampler_slots[already_bound_at].bound_to_slots;
			auto other_texture_unit = prog->sampler_slots[already_bound_at].texture_unit;
			if(texture_unit != other_texture_unit)
			{
				logint("texture id", tex->id);
				logint("other texture id", prog->sampler_slots[already_bound_at].bound_texture.ptr->id);
				logint("texture_unit", texture_unit);
				logint("other_texture_unit", other_texture_unit);
				panic("mismatch");
			}

			u64 bound_mask_iter = old_bound_mask;
			bound_to_slots |= old_bound_mask;
			// update all occurences with the new slot occupancy mask
			for(
				unsigned i = _First1PosU64(bound_mask_iter);
				bound_mask_iter != 0;
				i = _First1PosU64(bound_mask_iter), bound_mask_iter &= ~_Flag64(i))
			{
				prog->sampler_slots[i].bound_to_slots = bound_to_slots;
			}
		}
	}

	// finally, register the newly bound texture in the shader.
	*pslot = (struct ShaderTextureBinding) {
		.bound_texture = texture,
		.bound_to_slots = bound_to_slots,
		.texture_unit = texture_unit,
		.uniform_location = sampler_uniform_loc
	};
	prog->texture_units_used |= _Flag64(texture_unit);
	prog->sampler_slots_used |= _Flag64(sampler_slot);

	glUniform1i(sampler_uniform_loc, texture_unit);
}

struct RGLRasteriserState {
	struct RGLRasteriserConfig cfg;
};
static struct HandlePool rasteriser_states = HP_INIT(struct RGLRasteriserState);
void rgl_new_rasterisers(
	u32                              count,
	RGL_HANDLE(RGLRasteriserState)   handles[],
	struct RGLRasteriserConfig const opt_init_values[])
{
	handle_pool_alloc(&rasteriser_states, count, (void**)handles);

	if(opt_init_values)
		for(unsigned i = 0; i < count; i++)
			rgl_rasteriser_configure(handles[i], opt_init_values[i]);
}
void rgl_rasteriser_configure(
	RGL_HANDLE(RGLRasteriserState) handle,
	struct RGLRasteriserConfig     config)
{
	handle.ptr->cfg = config;
}

struct RGLBlendStateBake {
	enum GLBlendFunc     factor_src_colour, factor_src_alpha;
	enum GLBlendFunc     factor_dst_colour, factor_dst_alpha;
	enum GLBlendEquation func_colour,       func_alpha;
	struct RGL_fv4 constant;
};
struct RGLBlendState {
	struct RGLBlendStateBake bake;
	struct RGLBlendConfig cfg;
};
static struct HandlePool blend_states = HP_INIT(struct RGLBlendState);
void rgl_new_blend_states(
	u32                         count,
	RGL_HANDLE(RGLBlendState)   handles        [],
	struct RGLBlendConfig const opt_init_values[])
{
	handle_pool_alloc(&blend_states, count, (void**) handles);

	if(opt_init_values)
		for(unsigned i = 0; i < count; i++)
			rgl_blend_state_configure(handles[i], opt_init_values[i]);
}
void rgl_blend_state_configure(
	RGL_HANDLE(RGLBlendState) handle,
	struct RGLBlendConfig     config)
{
	auto blend = handle.ptr;
	blend->cfg = config;

	static enum GLBlendFunc const funcs[] = {
		[RGL_BLEND_FACTOR_0]                   = GL_ZERO,
		[RGL_BLEND_FACTOR_1]                   = GL_ONE,
		[RGL_BLEND_FACTOR_SRC_COLOUR]          = GL_SRC_COLOR,
		[RGL_BLEND_FACTOR_INV_SRC_COLOUR]      = GL_ONE_MINUS_SRC_COLOR,
		[RGL_BLEND_FACTOR_SRC_ALPHA]           = GL_SRC_ALPHA,
		[RGL_BLEND_FACTOR_INV_SRC_ALPHA]       = GL_ONE_MINUS_SRC_ALPHA,
		[RGL_BLEND_FACTOR_SAT_SRC_ALPHA]       = GL_SRC_ALPHA_SATURATE,
		[RGL_BLEND_FACTOR_DST_COLOUR]          = GL_DST_COLOR,
		[RGL_BLEND_FACTOR_INV_DST_COLOUR]      = GL_ONE_MINUS_DST_COLOR,
		[RGL_BLEND_FACTOR_DST_ALPHA]           = GL_DST_ALPHA,
		[RGL_BLEND_FACTOR_INV_DST_ALPHA]       = GL_ONE_MINUS_DST_ALPHA,
		[RGL_BLEND_FACTOR_CONSTANT_COLOUR]     = GL_CONSTANT_COLOR,
		[RGL_BLEND_FACTOR_INV_CONSTANT_COLOUR] = GL_ONE_MINUS_CONSTANT_COLOR,
		[RGL_BLEND_FACTOR_CONSTANT_ALPHA]      = GL_CONSTANT_ALPHA,
		[RGL_BLEND_FACTOR_INV_CONSTANT_ALPHA]  = GL_ONE_MINUS_CONSTANT_ALPHA,
	};
	blend->bake.factor_src_colour = funcs[config.factor_src_colour];
	blend->bake.factor_src_alpha  = funcs[config.factor_src_alpha];
	blend->bake.factor_dst_colour = funcs[config.factor_dst_colour];
	blend->bake.factor_dst_alpha  = funcs[config.factor_dst_alpha];

	static enum GLBlendEquation const eqs[] = {
		[RGL_BLEND_FUNC_ADD]              = GL_FUNC_ADD,
		[RGL_BLEND_FUNC_SUBTRACT]         = GL_FUNC_SUBTRACT,
		[RGL_BLEND_FUNC_REVERSE_SUBTRACT] = GL_FUNC_REVERSE_SUBTRACT
	};
	blend->bake.func_colour = eqs[config.func_colour];
	blend->bake.func_alpha  = eqs[config.func_alpha];

	const float factor = (1.f / 0x1000);
	blend->bake.constant = (struct RGL_fv4) {
		.x = config.constant.x * factor,
		.y = config.constant.y * factor,
		.z = config.constant.z * factor,
		.w = config.constant.w * factor
	};
}


struct RGLAlphaToCoverageState {
	struct RGLAlphaToCoverageConfig cfg;
};
static struct HandlePool alpha_to_coverage_states = HP_INIT(struct RGLAlphaToCoverageState);
void rgl_new_alpha_to_coverage_states(
	u32                                   count,
	RGL_HANDLE(RGLAlphaToCoverageState)   handles[],
	struct RGLAlphaToCoverageConfig const opt_init_values[])
{
	handle_pool_alloc(&alpha_to_coverage_states, count, (void**)handles);

	if(opt_init_values)
		for(unsigned i = 0; i < count; i++)
			rgl_alpha_to_coverage_state_configure(handles[i], opt_init_values[i]);
}
void rgl_alpha_to_coverage_state_configure(
	RGL_HANDLE(RGLAlphaToCoverageState) handle,
	struct RGLAlphaToCoverageConfig     config)
{
	handle.ptr->cfg = config;
}


struct RGLPipelineState {
	GLHandle program;

	struct RGLPipelineConfig cfg;
};
static struct HandlePool pipelines = HP_INIT(struct RGLPipelineState);
static RGL_HANDLE(RGLBlendState) current_blend_state = {};
static RGL_HANDLE(RGLAlphaToCoverageState) current_coverage_state = {};

void rgl_new_pipelines(
	u32                            count,
	RGL_HANDLE(RGLPipelineState)   handles        [],
	struct RGLPipelineConfig const opt_init_values[])
{
	handle_pool_alloc(&pipelines, count, (void**)handles);
	if(opt_init_values)
		for(unsigned i = 0; i < count; i++)
			rgl_pipeline_configure(handles[i], opt_init_values[i]);
}


static void pso_transition_solid_to_solid(
	struct RGLBlendState *, struct RGLAlphaToCoverageState *,
	struct RGLBlendState *, struct RGLAlphaToCoverageState *)
{
	;
}
static void pso_transition_blend_to_blend(
	struct RGLBlendState * from, struct RGLAlphaToCoverageState *,
	struct RGLBlendState * to,   struct RGLAlphaToCoverageState *)
{
	if(from == to) return;

	if(!from || from->cfg.blend_factor_packed != to->cfg.blend_factor_packed)
		glBlendFuncSeparate(
			to->bake.factor_src_colour, to->bake.factor_dst_colour,
			to->bake.factor_src_alpha,  to->bake.factor_dst_alpha);

	if(!from || from->cfg.blend_func_packed != to->cfg.blend_func_packed)
		glBlendEquationSeparate(to->bake.func_colour, to->bake.func_alpha);

	if(!from || from->cfg.constant_packed != to->cfg.constant_packed)
		glBlendColor(
			to->bake.constant.x,
			to->bake.constant.y,
			to->bake.constant.z,
			to->bake.constant.w);

	current_blend_state.ptr = to;
}
static void pso_transition_coverage_to_coverage(
	struct RGLBlendState *, struct RGLAlphaToCoverageState * from,
	struct RGLBlendState *, struct RGLAlphaToCoverageState * to)
{
	if(from == to) return;

	if(!from || from->cfg.occupy_mask != to->cfg.occupy_mask)
	{
		i16 mask = to->cfg.occupy_mask;
		u16 coverage = mask < 0 ? -mask : mask;
		glSampleCoverage(coverage * (1.f/256), mask < 0);
	}

	current_coverage_state.ptr = to;
}
static void pso_transition_solid_to_blend(
	struct RGLBlendState * from, struct RGLAlphaToCoverageState *,
	struct RGLBlendState * to,   struct RGLAlphaToCoverageState *)
{
	glEnable(GL_BLEND);
	pso_transition_blend_to_blend(from, NULL, to, NULL);
}
static void pso_transition_solid_to_coverage(
	struct RGLBlendState *, struct RGLAlphaToCoverageState * from,
	struct RGLBlendState *, struct RGLAlphaToCoverageState * to)
{
	glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
	pso_transition_coverage_to_coverage(NULL, from, NULL, to);
}

static void pso_transition_blend_to_solid(
	struct RGLBlendState *, struct RGLAlphaToCoverageState *,
	struct RGLBlendState *, struct RGLAlphaToCoverageState *)
{
	glDisable(GL_BLEND);
}
static void pso_transition_blend_to_coverage(
	struct RGLBlendState *, struct RGLAlphaToCoverageState * from,
	struct RGLBlendState *, struct RGLAlphaToCoverageState * to)
{
	glDisable(GL_BLEND);
	glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);

	pso_transition_coverage_to_coverage(NULL, from, NULL, to);
}

static void pso_transition_coverage_to_solid(
	struct RGLBlendState *, struct RGLAlphaToCoverageState *,
	struct RGLBlendState *, struct RGLAlphaToCoverageState *)
{
	glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
}
static void pso_transition_coverage_to_blend(
	struct RGLBlendState * from, struct RGLAlphaToCoverageState *,
	struct RGLBlendState * to,   struct RGLAlphaToCoverageState *)
{
	glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
	glEnable(GL_BLEND);

	pso_transition_blend_to_blend(from, NULL, to, NULL);
}

typedef void (*alpha_transition)(
	struct RGLBlendState *, struct RGLAlphaToCoverageState *,
	struct RGLBlendState *, struct RGLAlphaToCoverageState *);
static alpha_transition alpha_transitions[3][3] = {
	[RGL_SOLID] = {
		[RGL_SOLID]             = pso_transition_solid_to_solid,
		[RGL_BLEND]             = pso_transition_solid_to_blend,
		[RGL_ALPHA_TO_COVERAGE] = pso_transition_solid_to_coverage
	},
	[RGL_BLEND] = {
		[RGL_SOLID]             = pso_transition_blend_to_solid,
		[RGL_BLEND]             = pso_transition_blend_to_blend,
		[RGL_ALPHA_TO_COVERAGE] = pso_transition_blend_to_coverage
	},
	[RGL_ALPHA_TO_COVERAGE] = {
		[RGL_SOLID]             = pso_transition_coverage_to_solid,
		[RGL_BLEND]             = pso_transition_coverage_to_blend,
		[RGL_ALPHA_TO_COVERAGE] = pso_transition_coverage_to_coverage
	}
};

static RGL_HANDLE(RGLPipelineState) current_pipeline = {};

static void enact_alpha_state(struct RGLPipelineConfig * to)
{
	auto from = RGL_IS_NULL(current_pipeline) ? NULL : &current_pipeline.ptr->cfg;

	enum RGLAlphaMode from_mode = from ? from->rasteriser.ptr->cfg.alpha_mode : RGL_SOLID;
	enum RGLAlphaMode to_mode   = to->rasteriser.ptr->cfg.alpha_mode;
	alpha_transitions[from_mode][to_mode](
		current_blend_state.ptr, current_coverage_state.ptr,
		to->blend_state.ptr,     to->alpha_to_coverage_state.ptr);
}

static void enact_vertex_fetch(RGL_HANDLE(RGLVertexFetch) array) {
	void rgl_internal_vertex_array_enact_layout(
		RGL_HANDLE(RGLVertexFetch) handle,
		bool official,
		bool refresh);
	rgl_internal_vertex_array_enact_layout(array, true, false);
}
static RGL_HANDLE(RGLRasteriserState) current_rasteriser = {};
static void enact_rasteriser(struct RGLRasteriserState * to) {
	auto from = RGL_IS_NULL(current_rasteriser) ? NULL : &current_rasteriser.ptr->cfg;

	if(!from || from->cullMode != to->cfg.cullMode)
		switch((u8)to->cfg.cullMode)
		{
		case 0:
			glDisable(GL_CULL_FACE); break;
		case RGL_CULL_FRONT_FACE:
			glEnable(GL_CULL_FACE); glCullFace(GL_FRONT); break;
		case RGL_CULL_BACK_FACE:
			glEnable(GL_CULL_FACE); glCullFace(GL_BACK); break;
		case RGL_CULL_FRONT_FACE | RGL_CULL_BACK_FACE:
			glEnable(GL_CULL_FACE); glCullFace(GL_FRONT_AND_BACK); break;
		}

	if(!from || from->polygonMode != to->cfg.polygonMode)
		switch(to->cfg.polygonMode)
		{
		case RGL_POLYGON_FILL:
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); break;
		case RGL_POLYGON_WIREFRAME:
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE); break;
		}

	if(!from || from->windingOrder != to->cfg.windingOrder)
		glFrontFace(to->cfg.windingOrder == RGL_WINDING_ORDER_CLOCKWISE
			? GL_CW
			: GL_CCW);

	if(!from || from->depth_test != to->cfg.depth_test)
	{
		if(to->cfg.depth_test == RGL_DEPTH_DISABLED)
		{
			glDisable(GL_DEPTH_TEST);
		} else
		{
			if(!from || from->depth_test == RGL_DEPTH_DISABLED)
				glEnable(GL_DEPTH_TEST);

			glDepthFunc((enum GLDepthOrStencilFunc[]) {
				[RGL_DEPTH_ALWAYS] = GL_ALWAYS,
				[RGL_DEPTH_NEVER]  = GL_NEVER,
				[RGL_DEPTH_LT]     = GL_LESS,
				[RGL_DEPTH_LE]     = GL_LEQUAL,
				[RGL_DEPTH_EQ]     = GL_EQUAL,
				[RGL_DEPTH_NE]     = GL_NOTEQUAL,
				[RGL_DEPTH_GE]     = GL_GEQUAL,
				[RGL_DEPTH_GT]     = GL_GREATER
			}[to->cfg.depth_test]);
		}
	}
}

static void enact_pipeline_config(struct RGLPipelineConfig * to)
{
	auto from = RGL_IS_NULL(current_pipeline) ? NULL : &current_pipeline.ptr->cfg;

	if(!from || from->program.ptr != to->program.ptr)
		enact_program(to->program.ptr);
	if(!from || from->vertex_fetch.ptr != to->vertex_fetch.ptr)
		enact_vertex_fetch(to->vertex_fetch);
	if(!from || from->rasteriser.ptr != to->rasteriser.ptr)
		enact_rasteriser(to->rasteriser.ptr);

	enact_alpha_state(to);
}
void rgl_use_pipeline(RGL_HANDLE(RGLPipelineState) handle)
{
	if(RGL_IS_NULL(handle)) panic("pipeline is NULL");
	if(handle.ptr == current_pipeline.ptr) return;

	enact_pipeline_config(&handle.ptr->cfg);
	current_pipeline = handle;
}


void rgl_pipeline_configure(
	RGL_HANDLE(RGLPipelineState) handle,
	struct RGLPipelineConfig     config)
{
	if(RGL_IS_NULL(handle)) panic("pipeline is NULL");

	if(handle.ptr == current_pipeline.ptr)
		enact_pipeline_config(&config);

	handle.ptr->cfg = config;
	handle.ptr->program = config.program.ptr->handle;
}