def can_build(env, platform):
    # glslang is only needed when Vulkan, Direct3D 12, Metal or WebGPU-based
    # renderers are available, as OpenGL doesn't use glslang. The WebGPU
    # driver compiles the renderer's GLSL shaders to SPIR-V at runtime (then
    # to WGSL through spirv_preprocess), so it needs glslang too.
    return env["vulkan"] or env["d3d12"] or env["metal"] or env.get("webgpu", False)


def configure(env):
    pass
