#[compute]

#version 450

#VERSION_DEFINES

// Fills the TAG texture (rendering/tag_buffer/enabled) from what the colour pass drew: the tag's low and high 16 bits
// (RG16Uint, since WebGPU can't multisample R32Uint), joined here. A tag is an integer: samples can't be averaged, so
// a multisampled pixel takes its first sample.

#extension GL_EXT_samplerless_texture_functions : require

layout(local_size_x = 8, local_size_y = 8, local_size_z = 1) in;

#ifdef MODE_MULTISAMPLE
layout(set = 0, binding = 0) uniform utexture2DMS source_tag;
#else
layout(set = 0, binding = 0) uniform utexture2D source_tag;
#endif
layout(r32ui, set = 0, binding = 1) uniform restrict writeonly uimage2D dest_tag;

layout(push_constant, std430) uniform Params {
	ivec2 screen_size;
	uint pad0;
	uint pad1;
}
params;

void main() {
	ivec2 pos = ivec2(gl_GlobalInvocationID.xy);
	if (any(greaterThanEqual(pos, params.screen_size))) {
		return;
	}
	uvec4 drawn = texelFetch(source_tag, pos, 0);
	uint tag = (drawn.r & 0xFFFFu) | (drawn.g << 16u);
	imageStore(dest_tag, pos, uvec4(tag, 0u, 0u, 0u));
}
