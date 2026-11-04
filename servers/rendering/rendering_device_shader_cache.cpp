/**************************************************************************/
/*  rendering_device_shader_cache.cpp                                     */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include "rendering_device_shader_cache.h"

#include "core/crypto/crypto_core.h"
#include "core/io/file_access.h"
#include "core/io/marshalls.h"
#include "core/os/mutex.h"
#include "core/os/os.h"
#include "core/version.h"

namespace RDShaderCache {
#ifdef TOOLS_ENABLED
static Mutex cache_mutex;
static HashMap<String, Entry> export_entries;

Vector<Entry> snapshot() {
	MutexLock lock(cache_mutex);
	Vector<Entry> entries;
	for (const KeyValue<String, Entry> &item : export_entries) {
		entries.push_back(item.value);
	}
	return entries;
}
#endif

String path(const String &p_key, const String &p_driver) {
	return "res://.godot/shader_cache/external_rd/" + p_key + "." + p_driver + ".cache";
}

Vector<uint8_t> compile(RenderingDevice *p_rd, const Vector<RD::ShaderStageSPIRVData> &p_stages, const String &p_name) {
	CryptoCore::SHA256Context hash;
	hash.start();
	const CharString version = (String("external-rd-v1:" GODOT_VERSION_NUMBER ":") + GODOT_VERSION_HASH).utf8();
	hash.update((const uint8_t *)version.get_data(), version.length());
	for (const RD::ShaderStageSPIRVData &stage : p_stages) {
		uint8_t header[12];
		encode_uint32(stage.shader_stage, header);
		encode_uint64(stage.spirv.size(), header + 4);
		hash.update(header, sizeof(header));
		hash.update(stage.spirv.ptr(), stage.spirv.size());
	}
	uint8_t digest[32];
	hash.finish(digest);
	const String key = String::hex_encode_buffer(digest, sizeof(digest));
#ifdef TOOLS_ENABLED
	{
		MutexLock lock(cache_mutex);
		if (!export_entries.has(key)) {
			export_entries.insert(key, { key, p_name, p_stages });
		}
	}
#endif
	const String cache_path = path(key, OS::get_singleton()->get_current_rendering_driver_name());
	if (FileAccess::exists(cache_path)) {
		return FileAccess::get_file_as_bytes(cache_path);
	}
	return p_rd->shader_compile_binary_from_spirv(p_stages, p_name);
}
} // namespace RDShaderCache
