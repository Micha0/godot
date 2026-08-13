#include "register_types.h"

#include "modules/modules_enabled.gen.h"

#ifdef MODULE_GDSCRIPT_ENABLED
#include "gdlang_bridge.h"
#endif
#include "gdlang_scenes.h"

#include "core/config/engine.h"
#include "core/object/class_db.h"

static GDLangScenes *gdlang_scenes = nullptr;
static Ref<ResourceFormatLoaderGDLangScene> gdlang_scene_loader;

void initialize_gdlang_bridge_module(ModuleInitializationLevel p_level) {
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}

#ifdef MODULE_GDSCRIPT_ENABLED
	GDREGISTER_CLASS(GDLangBridge);
#endif
	GDREGISTER_CLASS(GDLangScenes);

	gdlang_scenes = memnew(GDLangScenes);
	Engine::get_singleton()->add_singleton(Engine::Singleton("GDLangScenes", GDLangScenes::get_singleton()));

	gdlang_scene_loader.instantiate();
	ResourceLoader::add_resource_format_loader(gdlang_scene_loader, true);
}

void uninitialize_gdlang_bridge_module(ModuleInitializationLevel p_level) {
	if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) {
		return;
	}

	ResourceLoader::remove_resource_format_loader(gdlang_scene_loader);
	gdlang_scene_loader.unref();

	if (gdlang_scenes != nullptr) {
		memdelete(gdlang_scenes);
		gdlang_scenes = nullptr;
	}
}
