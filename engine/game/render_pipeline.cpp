#include "./render_pipeline.h"

#include "../data/json/jsmnpp.h"
#include "../platf.h"

typedef data::json::object json_object;
typedef data::json::array json_array;
typedef data::json::value json_value;

static bool
read_string(const json_value& val, structs::string& out)
{
  if (val.type() != json_value::TYPE_STRING) {
    return false;
  }
  out = val.unwrap<data::json::string>();
  return out.getLength() > 0;
}

// a word of the file, one of `names`; the first when it is left out
static bool
read_choice(json_object& from, const char* key, const char* const* names, int count, int& out)
{
  out = 0;
  if (from.map()[key] == NULL) {
    return true;
  }
  structs::string word;
  if (read_string(from[key], word)) {
    for (int i = 0; i < count; ++i) {
      if (word == names[i]) {
        out = i;
        return true;
      }
    }
  }
  return false;
}

static bool
read_texture(json_object& from, render_pipeline::texture& out, bool& debug, structs::string& error)
{
  static const char* const formats[] = { "rgba8", "rgba16f", "rgba32f", "depth" }; // (as in texture_format)
  static const char* const filters[] = { "nearest", "linear" };
  static const char* const sizes[] = { "render", "shadow_map" };

  if (from.map()["name"] == NULL || !read_string(from["name"], out.name)) {
    error = "a texture without a name";
    return false;
  }
  const structs::string who = structs::string("texture \"") + out.name + "\": ";
  int format = 0, filter = 0, size = 0;
  if (from.map()["format"] == NULL || !read_choice(from, "format", formats, 4, format)) {
    error = who + "its format has to be rgba8, rgba16f, rgba32f or depth";
    return false;
  }
  if (!read_choice(from, "filter", filters, 2, filter)) {
    error = who + "its filter has to be nearest or linear";
    return false;
  }
  if (!read_choice(from, "size", sizes, 2, size)) {
    error = who + "its size has to be render or shadow_map";
    return false;
  }
  debug = from.map()["debug"] != NULL && from["debug"].type() == json_value::TYPE_BOOLEAN &&
          from["debug"].unwrap<data::json::boolean>();
  out.format = (render_pipeline::texture_format)format;
  out.linear = filter == 1;
  out.shadow_size = size == 1;
  return true;
}

static bool
read_setting(const json_value& val, render_pipeline::setting& out)
{
  out.values[0] = out.values[1] = out.values[2] = out.values[3] = 0.0f;
  if (val.type() == json_value::TYPE_BOOLEAN) {
    out.count = 0;
    out.values[0] = val.unwrap<data::json::boolean>() ? 1.0f : 0.0f;
    return true;
  }
  if (val.type() == json_value::TYPE_NUMBER) {
    out.count = 1;
    out.values[0] = (float)val.unwrap<data::json::number>();
    return true;
  }
  if (val.type() != json_value::TYPE_ARRAY) {
    return false;
  }
  const json_array& list = val.unwrap<json_array>();
  if (list.size() < 1 || list.size() > 4) {
    return false;
  }
  out.count = (int)list.size();
  for (uint32 i = 0; i < list.size(); ++i) {
    if (list[i].type() != json_value::TYPE_NUMBER) {
      return false;
    }
    out.values[i] = (float)list[i].unwrap<data::json::number>();
  }
  return true;
}

// words by their names
static bool
read_words(const json_value& val, structs::hashmap<structs::string, structs::string>& out)
{
  if (val.type() != json_value::TYPE_OBJECT) {
    return false;
  }
  const json_object& from = val.unwrap<json_object>();
  for (int i = 0; i < from.map().size(); ++i) {
    structs::string word;
    if (!read_string(from.map().values()[i], word)) {
      return false;
    }
    out.set(from.map().keys()[i], word);
  }
  return true;
}

static bool
read_pass(json_value& val, render_pipeline::pass& out, structs::string& error)
{
  if (read_string(val, out.name)) {
    return true;
  }
  if (val.type() != json_value::TYPE_OBJECT || !read_string(val.unwrap<json_object>()["name"], out.name)) {
    error = "a pass is written as its name, or as { \"name\": ... }";
    return false;
  }
  json_object& from = val.unwrap<json_object>();
  const structs::string who = structs::string("pass \"") + out.name + "\": ";
  for (int i = 0; i < from.map().size(); ++i) {
    const structs::string& key = from.map().keys()[i];
    const json_value& entry = from.map().values()[i];
    if (key == "name") {
      continue;
    }
    if (key == "shader" || key == "writes") {
      structs::string word;
      if (!read_string(entry, word)) {
        error = who + "its \"" + key + "\" has to be a word";
        return false;
      }
      if (key == "shader") {
        out.shaders.set("", word);
      } else {
        out.writes = word;
      }
    } else if (key == "shaders" || key == "reads") {
      if (!read_words(entry, key == "reads" ? out.reads : out.shaders)) {
        error = who + "its \"" + key + "\" have to be words by their names";
        return false;
      }
    } else if (key == "settings" && entry.type() == json_value::TYPE_OBJECT) {
      const json_object& settings = entry.unwrap<json_object>();
      for (int si = 0; si < settings.map().size(); ++si) {
        render_pipeline::setting one;
        one.name = settings.map().keys()[si];
        if (!read_setting(settings.map().values()[si], one)) {
          error = who + "the setting \"" + one.name + "\" has to be a number, up to four of them, or true or false";
          return false;
        }
        out.settings.push_back(one);
      }
    } else {
      error = who + "\"" + key + "\" is not something a pass has";
      return false;
    }
  }
  return true;
}

static bool
read_pipeline(json_object& root, render_pipeline& out, structs::string& error)
{
  if (root.map()["textures"] == NULL || root["textures"].type() != json_value::TYPE_ARRAY ||
      root.map()["passes"] == NULL || root["passes"].type() != json_value::TYPE_ARRAY) {
    error = "it needs a list \"textures\" and a list \"passes\"";
    return false;
  }

  json_array& textures = root["textures"].unwrap<json_array>();
  for (uint32 i = 0; i < textures.size(); ++i) {
    if (textures[i].type() != json_value::TYPE_OBJECT) {
      error = "a texture is written as { \"name\": ..., \"format\": ... }";
      return false;
    }
    render_pipeline::texture tex;
    bool debug = false;
    if (!read_texture(textures[i].unwrap<json_object>(), tex, debug, error)) {
      return false;
    }
#ifndef ENV_MODE_DEBUG
    if (debug) {
      continue;
    }
#endif
    if (out.has_texture(tex.name.cstr())) {
      error = structs::string("texture \"") + tex.name + "\" is there twice";
      return false;
    }
    out.textures.push_back(tex);
  }

  json_array& passes = root["passes"].unwrap<json_array>();
  for (uint32 i = 0; i < passes.size(); ++i) {
    render_pipeline::pass pass;
    if (!read_pass(passes[i], pass, error)) {
      return false;
    }
    if (out.has_pass(pass.name.cstr())) {
      error = structs::string("pass \"") + pass.name + "\" is there twice";
      return false;
    }
    out.passes.push_back(pass);
  }
  return true;
}

bool
render_pipeline::load(const structs::string& path, structs::string& error)
{
  textures.clear();
  passes.clear();
  if (!platf::fileExists(path.cstr())) {
    error = "no such file";
    return false;
  }
  json_object* root = NULL;
  data::json::parse_file(path.cstr(), root);
  if (root == NULL) {
    error = "it is not valid JSON";
    return false;
  }
  const bool ok = read_pipeline(*root, *this, error);
  delete root;
  return ok;
}

const render_pipeline::texture*
render_pipeline::find_texture(const char* name) const
{
  for (int i = 0; i < textures.size(); ++i) {
    if (textures[i].name == name) {
      return &textures[i];
    }
  }
  return NULL;
}

const render_pipeline::pass*
render_pipeline::find_pass(const char* name) const
{
  for (int i = 0; i < passes.size(); ++i) {
    if (passes[i].name == name) {
      return &passes[i];
    }
  }
  return NULL;
}

const render_pipeline::setting*
render_pipeline::pass::find_setting(const char* key) const
{
  for (int i = 0; i < settings.size(); ++i) {
    if (settings[i].name == key) {
      return &settings[i];
    }
  }
  return NULL;
}

float
render_pipeline::pass::number(const char* key, float otherwise) const
{
  const setting* found = find_setting(key);
  return found != NULL ? found->values[0] : otherwise;
}
