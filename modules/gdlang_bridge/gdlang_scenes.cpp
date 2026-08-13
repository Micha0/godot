#include "gdlang_scenes.h"

#include "core/object/class_db.h"

GDLangScenes *GDLangScenes::singleton = nullptr;

GDLangScenes *GDLangScenes::get_singleton() {
	return singleton;
}

void GDLangScenes::_bind_methods() {
	ClassDB::bind_method(D_METHOD("register_scene", "path", "factory"), &GDLangScenes::register_scene);
	ClassDB::bind_method(D_METHOD("unregister_scene", "path"), &GDLangScenes::unregister_scene);
	ClassDB::bind_method(D_METHOD("has_scene", "path"), &GDLangScenes::has_scene);
	ClassDB::bind_method(D_METHOD("get_registered_scenes"), &GDLangScenes::get_registered_scenes);
	ClassDB::bind_method(D_METHOD("clear"), &GDLangScenes::clear);
}

void GDLangScenes::register_scene(const String &p_path, const Callable &p_factory) {
	ERR_FAIL_COND_MSG(!p_path.begins_with("res://"), vformat("gdlang scene path must be a res:// path: %s", p_path));
	ERR_FAIL_COND_MSG(!p_factory.is_valid(), vformat("gdlang scene factory for '%s' is not a valid Callable.", p_path));
	factories[p_path.simplify_path()] = p_factory;
}

void GDLangScenes::unregister_scene(const String &p_path) {
	factories.erase(p_path.simplify_path());
}

bool GDLangScenes::has_scene(const String &p_path) const {
	return factories.has(p_path.simplify_path());
}

PackedStringArray GDLangScenes::get_registered_scenes() const {
	PackedStringArray paths;
	for (const KeyValue<String, Callable> &entry : factories) {
		paths.push_back(entry.key);
	}
	paths.sort();
	return paths;
}

void GDLangScenes::clear() {
	factories.clear();
}

Ref<PackedScene> GDLangScenes::make_scene(const String &p_path) const {
	const String path = p_path.simplify_path();
	HashMap<String, Callable>::ConstIterator entry = factories.find(path);
	if (!entry) {
		return Ref<PackedScene>();
	}
	Ref<PackedScene> scene;
	scene.instantiate();
	scene->set_instantiation_override(entry->value);
	return scene;
}

GDLangScenes::GDLangScenes() {
	singleton = this;
}

GDLangScenes::~GDLangScenes() {
	if (singleton == this) {
		singleton = nullptr;
	}
}

Ref<Resource> ResourceFormatLoaderGDLangScene::load(const String &p_path, const String &p_original_path, Error *r_error, bool p_use_sub_threads, float *r_progress, CacheMode p_cache_mode) {
	GDLangScenes *scenes = GDLangScenes::get_singleton();
	if (r_error) {
		*r_error = ERR_FILE_NOT_FOUND;
	}
	ERR_FAIL_NULL_V(scenes, Ref<Resource>());
	const String path = p_original_path.is_empty() ? p_path : p_original_path;
	Ref<PackedScene> scene = scenes->make_scene(path);
	ERR_FAIL_COND_V_MSG(scene.is_null(), Ref<Resource>(), vformat("no gdlang scene factory registered for '%s'.", path));
	if (r_error) {
		*r_error = OK;
	}
	return scene;
}

void ResourceFormatLoaderGDLangScene::get_recognized_extensions(List<String> *p_extensions) const {
	GDLangScenes *scenes = GDLangScenes::get_singleton();
	if (scenes == nullptr || scenes->get_registered_scenes().is_empty()) {
		return;
	}
	p_extensions->push_back("tscn");
	p_extensions->push_back("scn");
}

bool ResourceFormatLoaderGDLangScene::recognize_path(const String &p_path, const String &p_for_type) const {
	GDLangScenes *scenes = GDLangScenes::get_singleton();
	return scenes != nullptr && scenes->has_scene(p_path);
}

bool ResourceFormatLoaderGDLangScene::handles_type(const String &p_type) const {
	return p_type == "PackedScene";
}

String ResourceFormatLoaderGDLangScene::get_resource_type(const String &p_path) const {
	GDLangScenes *scenes = GDLangScenes::get_singleton();
	if (scenes != nullptr && scenes->has_scene(p_path)) {
		return "PackedScene";
	}
	return "";
}

bool ResourceFormatLoaderGDLangScene::exists(const String &p_path) const {
	GDLangScenes *scenes = GDLangScenes::get_singleton();
	return scenes != nullptr && scenes->has_scene(p_path);
}
