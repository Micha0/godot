/**************************************************************************/
/*  script_profile_dump.h                                                 */
/**************************************************************************/
/* Hard Vacuum carry-patch.                                               */
/* Dumps per-GDScript-function timings to a JSONL file each frame         */
/* without requiring --remote-debug. Driven by main.cpp when              */
/* --script-profile-out <path> is passed.                                 */
/**************************************************************************/

#ifndef SCRIPT_PROFILE_DUMP_H
#define SCRIPT_PROFILE_DUMP_H

#include "core/string/ustring.h"

class ScriptProfileDump {
public:
	// Call at arg-parse time so GDScript compilation keeps function
	// signatures (the compiler's signature pass is gated on this flag
	// OR EngineDebugger::is_active()).
	static void arm();
	static void start(const String &p_path, int p_max_funcs);
	static void tick(uint64_t p_frame_ticks, uint64_t p_process_ticks,
			uint64_t p_physics_ticks, double p_physics_frame_time);
	static void stop();
	// True from arm() onwards (so script compilation captures signatures)
	// until stop() — even during the window before the file is opened.
	static bool is_active();
};

#endif // SCRIPT_PROFILE_DUMP_H
