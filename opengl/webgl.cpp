#include "webgl.h"

EXPORT void glMultiDrawArrays_fallback(
	enum GLPrimitive primitive,
	u32 * starts,
	u32 * counts,
	u32 count)
{
	for(u32 i = 0; i < count; i++)
		glDrawArrays(primitive, starts[i], counts[i]);
}

// To emulate multiDrawElements, we could prepare a larger index buffer that contains multiple invocations in one contiguous index sequence. This only works if there is some amount of consistency across frames and ideally we also know it ahead of time, and we have a unified vertex buffer already. If multiDraw relies on drawID, that complicates things by a lot, though, as we would need to put the draw ID into the per-vertex data. It's best not to rely on drawID if possible, or to at least provide a fallback path that does not rely on it. And it is best to implement the fallback first, and see that it achieves adequate performance, before investing into performance on higher end devices.
EXPORT void glMultiDrawElements_fallback(
	enum GLPrimitive primitive,
	u32 * counts,
	enum GLType index_type,
	u32 * starts,
	u32 count)
{
	for(u32 i = 0; i < count; i++)
		glDrawElements(
			primitive,
			counts[i],
			index_type,
			starts[i]);
}

EXPORT void glMultiDrawArraysInstanced_fallback(
	enum GLPrimitive primitive,
	u32 * starts,
	u32 * counts,
	u32 * instances,
	u32 count)
{
	for(u32 i = 0; i < count; i++)
		glDrawArraysInstanced(
			primitive,
			starts[i],
			counts[i],
			instances[i]);
}

EXPORT void glMultiDrawElementsInstanced_fallback(
	enum GLPrimitive primitive,
	u32 * counts,
	enum GLType index_type,
	u32 * starts,
	u32 * instances,
	u32 count)
{
	for(u32 i = 0; i < count; i++)
		glDrawElementsInstanced(
			primitive,
			counts[i],
			index_type,
			starts[i],
			instances[i]);
}

// If instancing has to be emulated, then it is best to not issue one drawcall per instance, and instead have a mesh that contains multiple instances, and to use a texture for instanced attributes. Additionally, the mesh has a per-vertex InstanceID (u8), which lets us differentiate between the batched instances in the same mesh, and lets us look up the per-instance attributes from the texture. A shader uniform would then add an offset to the InstanceID for each draw call. However, WebGL does not guarantee availability of textures in vertex shaders. Additionally, a higher-precision texture format is probably required (float or at least half float or something) for the instanced attributes. If these do not work, then we are stuck with manually passing uniforms and only having one instance per draw call. This means we want an emulation/abstraction of instancing that is aware of these restrictions and can communicate its requirements (for example whether u8 textures are sufficient).
EXPORT void glDrawArraysInstanced_fallback(
	enum GLPrimitive primitive,
	u32 start,
	u32 count,
	u32 instances)
{
	for(u32 i = 0; i < instances; i++)
		glDrawArrays(
			primitive,
			start,
			count);
}

EXPORT void glDrawElementsInstanced_fallback(
	enum GLPrimitive primitive,
	u32 count,
	enum GLType index_type,
	u32 start,
	u32 instances)
{
	for(u32 i = 0; i < instances; i++)
		glDrawElements(
			primitive,
			count,
			index_type,
			start);
}