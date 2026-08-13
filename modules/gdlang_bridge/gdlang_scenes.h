#pragma once

#include "core/io/resource_loader.h"
#include "core/object/object.h"
#include "core/templates/hash_map.h"
#include "scene/resources/packed_scene.h"

class GDLangScenes : public Object {
	GDCLASS(GDLangScenes, Object)

	static GDLangScenes *singleton;

	HashMap<String, Callable> factories;

protected:
	static void _bind_methods();

public:
	static GDLangScenes *get_singleton();

	void register_scene(const String &p_path, const Callable &p_factory);
	void unregister_scene(const String &p_path);
	bool has_scene(const String &p_path) const;
	PackedStringArray get_registered_scenes() const;
	void clear();

	Ref<PackedScene> make_scene(const String &p_path) const;

	GDLangScenes();
	~GDLangScenes();
};

class ResourceFormatLoaderGDLangScene : public ResourceFormatLoader {
public:
	virtual Ref<Resource> load(const String &p_path, const String &p_original_path = "", Error *r_error = nullptr, bool p_use_sub_threads = false, float *r_progress = nullptr, CacheMode p_cache_mode = CACHE_MODE_REUSE) override;
	virtual void get_recognized_extensions(List<String> *p_extensions) const override;
	virtual bool recognize_path(const String &p_path, const String &p_for_type = "") const override;
	virtual bool handles_type(const String &p_type) const override;
	virtual String get_resource_type(const String &p_path) const override;
	virtual bool exists(const String &p_path) const override;
};
