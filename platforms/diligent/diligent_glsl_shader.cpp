#include "./diligent_glsl_shader.h"

#include <engine/rend/shader_metadata.h>

#include "engine/macros.h"
#include "engine/platf.h"
#include "engine/platf/abstrfile.h"

#include <cstdio>
#include <string>
#include <vector>

namespace rend {
namespace diligent_backend {

namespace {

static bool
file_exists(const std::string& path)
{
  return platf::fileExists(path.c_str());
}

static std::string
read_file_text(const std::string& path)
{
  if (!file_exists(path)) {
    return std::string();
  }
  platf::file_ifc* file = platf::openFile(path.c_str(), "rb");
  std::string text((size_t)file->totalSize(), '\0');
  if (!text.empty()) {
    text.resize((size_t)file->read(&text[0], 1, (_size)text.size()));
  }
  platf::discardFile(file);
  return text;
}

static std::string
parent_dir(const std::string& path)
{
  size_t slash = path.find_last_of("/\\");
  if (slash == std::string::npos) {
    return std::string();
  }
  return path.substr(0, slash + 1);
}

static std::string
trim_copy(const std::string& value)
{
  size_t start = 0;
  while (start < value.size() && (value[start] == ' ' || value[start] == '\t' ||
                                  value[start] == '\r' || value[start] == '\n')) {
    ++start;
  }
  size_t end = value.size();
  while (end > start && (value[end - 1] == ' ' || value[end - 1] == '\t' ||
                         value[end - 1] == '\r' || value[end - 1] == '\n')) {
    --end;
  }
  return value.substr(start, end - start);
}

static std::string
expand_shader_includes(const std::string& path,
                       const std::string& raw,
                       std::vector<std::string>& include_stack)
{
  std::string dest;
  size_t cursor = 0;
  const std::string dir = parent_dir(path);

  while (cursor < raw.size()) {
    size_t open = raw.find("{-{", cursor);
    if (open == std::string::npos) {
      dest.append(raw, cursor, raw.size() - cursor);
      break;
    }

    dest.append(raw, cursor, open - cursor);
    size_t close = raw.find("}-}", open);
    if (close == std::string::npos) {
      dest.append(raw, open, raw.size() - open);
      break;
    }

    std::string include_rel = trim_copy(raw.substr(open + 3, close - open - 3));
    // (from the shaders folder, or else from the folder of the file)
    std::string include_path =
      std::string(rend::shader_data_dir()) + "shaders/" + include_rel;
    if (!file_exists(include_path)) {
      include_path = dir + include_rel;
    }
    for (size_t i = 0; i < include_stack.size(); ++i) {
      if (include_stack[i] == include_path) {
        mLOG_FATAL("Loop detected in includes of shader \"%s\".", path.c_str());
        return std::string();
      }
    }

    std::string include_raw = read_file_text(include_path);
    if (include_raw.empty() && !file_exists(include_path)) {
      mLOG(platf::log_type::ERROR,
           "Diligent GLSL: missing include %s for %s",
           include_path.c_str(),
           path.c_str());
      return std::string();
    }

    include_stack.push_back(include_path);
    dest += expand_shader_includes(include_path, include_raw, include_stack);
    include_stack.pop_back();
    cursor = close + 3;
  }

  return dest;
}

static std::string
load_glsl_source_with_includes(const std::string& shader_path)
{
  std::vector<std::string> include_stack;
  include_stack.push_back(shader_path);
  std::string raw = read_file_text(shader_path);
  if (raw.empty() && !file_exists(shader_path)) {
    return std::string();
  }
  return expand_shader_includes(shader_path, raw, include_stack);
}

}

Diligent::RefCntAutoPtr<Diligent::IShader>
create_glsl_shader_from_file(Diligent::IRenderDevice* device,
                             const char* shader_relative_path,
                             Diligent::SHADER_TYPE shader_type,
                             const Diligent::ShaderMacro* macros)
{
  if (device == NULL || shader_relative_path == NULL) {
    return Diligent::RefCntAutoPtr<Diligent::IShader>();
  }

  const char* data_root = rend::shader_data_dir();
  if (data_root == NULL) {
    mLOG(platf::log_type::ERROR,
         "Diligent GLSL: shader data dir not set (call rend::set_shader_data_dir).");
    return Diligent::RefCntAutoPtr<Diligent::IShader>();
  }

  std::string shader_path = std::string(data_root) + shader_relative_path;
  std::string source = load_glsl_source_with_includes(shader_path);
  if (source.empty()) {
    mLOG(platf::log_type::ERROR,
         "Diligent GLSL: failed to load %s",
         shader_path.c_str());
    return Diligent::RefCntAutoPtr<Diligent::IShader>();
  }

  Diligent::ShaderCreateInfo shader_ci;
  shader_ci.SourceLanguage = Diligent::SHADER_SOURCE_LANGUAGE_GLSL;
  shader_ci.Desc.ShaderType = shader_type;
  shader_ci.EntryPoint = "main";
  shader_ci.Source = source.c_str();
  if (macros != nullptr) {
    Diligent::Uint32 macro_count = 0;
    while (macros[macro_count].Name != nullptr) {
      ++macro_count;
    }
    if (macro_count > 0) {
      shader_ci.Macros = Diligent::ShaderMacroArray{macros, macro_count};
    }
  }

  std::string shader_name = std::string("glsl ") + shader_relative_path;
  shader_ci.Desc.Name = shader_name.c_str();

  Diligent::RefCntAutoPtr<Diligent::IShader> shader;
  device->CreateShader(shader_ci, &shader);
  if (shader == NULL) {
    mLOG(platf::log_type::ERROR,
         "Diligent GLSL: compile failed for %s",
         shader_path.c_str());
  }
  return shader;
}

}
}
