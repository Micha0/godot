/**************************************************************************/
/*  script_profile_dump.cpp                                               */
/**************************************************************************/
/* Hard Vacuum carry-patch — see script_profile_dump.h.                   */
/**************************************************************************/

#include "script_profile_dump.h"

#include "core/config/project_settings.h"
#include "core/io/file_access.h"
#include "core/io/json.h"
#include "core/object/script_language.h"
#include "core/string/print_string.h"
#include "core/templates/hash_map.h"
#include "core/templates/sort_array.h"
#include "core/templates/vector.h"
#include "core/version.h"

namespace {

// All non-trivial profiler state lives in a heap struct behind a raw pointer, so nothing has a
// static constructor or (crucially) a static destructor. A file-scope Ref/Vector/HashMap would
// destruct at program exit in undefined order relative to StringName::cleanup(); a lingering
// HashMap<StringName,int> key destroyed after that teardown is the classic "StringName after
// cleanup" shutdown crash. Allocating in start() and freeing in stop() keeps every StringName and
// Ref inside the engine's live window.
struct ProfileState {
	Ref<FileAccess> file;
	Vector<ScriptLanguage::ProfilingInfo> info;
	Vector<ScriptLanguage::ProfilingInfo *> ptrs;
	HashMap<StringName, int> sig_map;
	int max_funcs = 16;
	uint64_t frame = 0;
};

ProfileState *g_state = nullptr;
bool g_armed = false;

struct ProfileInfoSort {
	bool operator()(ScriptLanguage::ProfilingInfo *A, ScriptLanguage::ProfilingInfo *B) const {
		return A->total_time > B->total_time;
	}
};

} // namespace

bool ScriptProfileDump::is_active() {
	return g_armed || (g_state != nullptr && g_state->file.is_valid());
}

void ScriptProfileDump::arm() {
	g_armed = true;
}

void ScriptProfileDump::start(const String &p_path, int p_max_funcs) {
	if (g_state != nullptr) {
		return;
	}
	Ref<FileAccess> file = FileAccess::open(p_path, FileAccess::WRITE);
	if (file.is_null()) {
		print_error(vformat("--script-profile-out: open failed for '%s'", p_path));
		return;
	}
	g_state = memnew(ProfileState);
	g_state->file = file;
	g_state->max_funcs = MAX(1, p_max_funcs);
	int max_buf = GLOBAL_GET("debug/settings/profiler/max_functions");
	g_state->info.resize(MAX(g_state->max_funcs * 4, max_buf));
	g_state->ptrs.resize(g_state->info.size());
	g_state->frame = 0;
	for (int i = 0; i < ScriptServer::get_language_count(); i++) {
		ScriptServer::get_language(i)->profiling_start();
	}
	Dictionary header;
	header["kind"] = "header";
	header["godot_version"] = String(GODOT_VERSION_FULL_NAME);
	header["max_funcs"] = g_state->max_funcs;
	g_state->file->store_line(JSON::stringify(header));
	print_line(vformat("[script-profile] capturing → %s", p_path));
}

void ScriptProfileDump::tick(uint64_t p_frame_ticks, uint64_t p_process_ticks,
		uint64_t p_physics_ticks, double p_physics_frame_time) {
	if (g_state == nullptr || g_state->file.is_null()) {
		return;
	}
	int ofs = 0;
	for (int i = 0; i < ScriptServer::get_language_count(); i++) {
		ofs += ScriptServer::get_language(i)->profiling_get_frame_data(
				g_state->info.ptrw() + ofs, g_state->info.size() - ofs);
	}
	for (int i = 0; i < ofs; i++) {
		g_state->ptrs.write[i] = &g_state->info.write[i];
	}
	SortArray<ScriptLanguage::ProfilingInfo *, ProfileInfoSort> sa;
	sa.sort(g_state->ptrs.ptrw(), ofs);
	int to_send = MIN(ofs, g_state->max_funcs);

	for (int i = 0; i < to_send; i++) {
		const StringName &sig = g_state->ptrs[i]->signature;
		if (!g_state->sig_map.has(sig)) {
			int idx = g_state->sig_map.size();
			g_state->sig_map[sig] = idx;
			Dictionary sig_rec;
			sig_rec["kind"] = "sig";
			sig_rec["id"] = idx;
			sig_rec["name"] = String(sig);
			g_state->file->store_line(JSON::stringify(sig_rec));
		}
	}

	Array funcs;
	for (int i = 0; i < to_send; i++) {
		Array f;
		f.push_back(g_state->sig_map[g_state->ptrs[i]->signature]);
		f.push_back(g_state->ptrs[i]->call_count);
		f.push_back(double(g_state->ptrs[i]->self_time) / 1000000.0);
		f.push_back(double(g_state->ptrs[i]->total_time) / 1000000.0);
		f.push_back(double(g_state->ptrs[i]->internal_time) / 1000000.0);
		funcs.push_back(f);
	}

	Dictionary frame_rec;
	frame_rec["kind"] = "frame";
	frame_rec["n"] = int64_t(g_state->frame++);
	frame_rec["ft_s"] = double(p_frame_ticks) / 1000000.0;
	frame_rec["pt_s"] = double(p_process_ticks) / 1000000.0;
	frame_rec["pht_s"] = double(p_physics_ticks) / 1000000.0;
	frame_rec["phft_s"] = p_physics_frame_time;
	frame_rec["fns"] = funcs;
	g_state->file->store_line(JSON::stringify(frame_rec));
}

void ScriptProfileDump::stop() {
	g_armed = false;
	if (g_state == nullptr) {
		return;
	}
	for (int i = 0; i < ScriptServer::get_language_count(); i++) {
		ScriptServer::get_language(i)->profiling_stop();
	}
	if (g_state->file.is_valid()) {
		g_state->file->flush();
	}
	uint64_t frames = g_state->frame;
	memdelete(g_state);
	g_state = nullptr;
	print_line(vformat("[script-profile] wrote %d frames", int(frames)));
}
