#include <engine/rend/shader_source_loader.h>

#include "engine/macros.h"
#include "engine/platf.h"
#include "engine/res.h"
#include "engine/structs.h"

#include <engine/rend/shader_metadata.h>

#include <string.h>

namespace rend {

// An include is a path from the shaders folder of the data, or else from the
// folder of the file that has it.
static structs::string
include_path(platf::file_ifc* from, const structs::string& name)
{
  if (shader_data_dir() != NULL) {
    const structs::string shared =
      structs::string(shader_data_dir()) + "shaders/" + name;
    if (platf::fileExists(shared.cstr())) {
      return shared;
    }
  }
  return from->dir() + name;
}

static structs::string
read_shader_source_file(platf::file_ifc* file,
                        structs::list<structs::string>& reccheck_list)
{
  if (reccheck_list.size() == 0) {
    reccheck_list.push_back(file->filename());
  }
  res::stream stream = res::stream(file);
  ASSERT(stream.size() > 0);
  if (stream.size() == 0) {
    return NULL_STR;
  }

  structs::string rawstr = structs::string(stream.size());
  // files are opened in text mode, so CRLF line endings shrink what fread
  // returns below the file size; keep only what was actually read (the rest
  // of the buffer is fill and would end up in the shader source)
  {
    const _size got = file->read(rawstr.cstr(), 1, stream.size());
    rawstr.cstr()[got < stream.size() ? got : stream.size()] = '\0';
    rawstr.recomputeGetLength();
  }

  structs::string dest = structs::string();

  _size popind = platf::str_find("{-{", rawstr.cstr(), 0);
  _size clpopind = 0;
  popind = popind != cNPOS ? popind : rawstr.getLength();
  while (popind < rawstr.getLength()) {
    dest += structs::string(rawstr.cstr(), clpopind, popind);
    clpopind = platf::str_find("}-}", rawstr.cstr(), popind) + 3;
    structs::string filename__ =
      structs::string(rawstr.cstr(), popind + 3, clpopind - 3);
    filename__ = platf::trim(filename__);

    const structs::string filename__full = include_path(file, filename__);
    if (!platf::fileExists(filename__full.cstr())) {
      mLOG(platf::log_type::ERROR,
           "Shader %s: there is no include \"%s\".",
           file->filename().cstr(),
           filename__.cstr());
      return NULL_STR;
    }
    platf::file_ifc* fil_ = platf::openFile(filename__full.cstr(), "r");
    bool includeLoopDetected =
      reccheck_list.find(filename__) != reccheck_list.end();

    if (includeLoopDetected) {
      mLOG_FATAL("Loop detected in includes of shader \"%s\".",
                 file->filename().cstr());
    }

    if (!includeLoopDetected) {
      structs::list<structs::string> incl_levnext = reccheck_list;
      incl_levnext.push_back(filename__);
      structs::string included = read_shader_source_file(fil_, incl_levnext);
      dest += included;
      if (included.getLength() > 0 &&
          included.cstr()[included.getLength() - 1] != '\n') {
        dest += structs::string("\n");
      }
    }

    popind = platf::str_find("{-{", rawstr.cstr(), clpopind);
    popind = popind != cNPOS ? popind : rawstr.getLength();

    platf::discardFile(fil_);
  }
  dest += structs::string(rawstr.cstr(), clpopind, popind);
  return dest;
}

static structs::string
shader_preamble(bool editor_mode)
{
#if ENV_PLATF == cENV_WEB
  (void)editor_mode;
  return structs::string("#version 300 es\n"
                         "#define ENV_GLES 1\n"
                         "precision highp float;\n"
                         "precision highp int;\n"
                         "precision highp sampler2D;\n"
                         "precision highp sampler2DArray;\n"
                         "precision highp sampler2DShadow;\n"
                         "precision highp sampler3D;\n");
#else
  if (editor_mode) {
    return structs::string("#version 330\n"
                           "#extension GL_ARB_shader_bit_encoding : enable\n"
                           "precision highp float;\n"
                           "precision highp sampler2DArray;\n"
                           "precision highp sampler2D;\n"
                           "#define ENV_MODE_DEBUG\n");
  }
#if defined(ENV_MODE_DEBUG)
  return structs::string("#version 330\n"
                         "#extension GL_ARB_shader_bit_encoding : enable\n"
                         "precision highp float;\n"
                         "precision highp sampler2DArray;\n"
                         "precision highp sampler2D;\n"
                         "#define ENV_MODE_DEBUG\n");
#else
  return structs::string("#version 330\n"
                         "#extension GL_ARB_shader_bit_encoding : enable\n"
                         "precision mediump float;\n"
                         "precision mediump sampler2DArray;\n"
                         "precision mediump sampler2D;\n");
#endif
#endif
}

// What comes from Slang has no defines left in it: shader_tool makes a file for
// each set of them, "x.frag+A+B" beside "x.frag", and tells in the second line
// which ones the shader knows. Other files stay as they are, and get the
// defines as text. Empty: there is no such file.
static structs::string
made_variant(
  const char* path,
  const structs::hashmap<structs::string, structs::string>& defines,
  bool debug,
  bool& is_made)
{
  is_made = false;
  char head[1024] = { '\0' };
  platf::file_ifc* file = platf::openFile(path, "r");
  if (file == NULL) {
    return NULL_STR;
  }
  const _size got = file->read(head, 1, sizeof(head) - 1);
  platf::discardFile(file);
  head[got < sizeof(head) ? got : sizeof(head) - 1] = '\0';

  static const char made[] = "// made from ";
  static const char known[] = "// knows:";
  const char* line = strchr(head, '\n');
  if (strncmp(head, made, sizeof(made) - 1) != 0 || line == NULL || strncmp(line + 1, known, sizeof(known) - 1) != 0) {
    return structs::string(path);
  }
  is_made = true;

  // (the line has them by the alphabet, as the file names)
  structs::string out(path);
  for (const char* at = line + sizeof(known); *at == ' ';) {
    const char* end = ++at;
    while (*end != ' ' && *end != '\n' && *end != '\0') {
      ++end;
    }
    const structs::string name(at, 0, (_size)(end - at));
    if (defines.get(name) != NULL) {
      out = out + "+" + name;
    }
    at = end;
  }
  const structs::string with_debug = out + "+ENV_MODE_DEBUG";
  if (debug && platf::fileExists(with_debug.cstr())) {
    return with_debug;
  }
  if (!platf::fileExists(out.cstr())) {
    mLOG(platf::log_type::ERROR,
         "Shader \"%s\" is not made: its .slang needs a \"// variant:\" line with these defines.",
         out.cstr());
    return NULL_STR;
  }
  return out;
}

structs::string
build_shader_compile_source(
  const char* shader_file_path,
  const structs::hashmap<structs::string, structs::string>& compile_defines,
  bool editor_mode)
{
  if (shader_file_path == NULL || shader_file_path[0] == '\0') {
    return NULL_STR;
  }
#if defined(ENV_MODE_DEBUG)
  const bool debug = true;
#else
  const bool debug = editor_mode;
#endif
  bool is_made = false;
  const structs::string made = made_variant(shader_file_path, compile_defines, debug, is_made);
  if (made.is_empty()) {
    return NULL_STR;
  }
  const structs::string body = load_shader_source_with_includes(made.cstr());
  if (body == NULL_STR || body.getLength() == 0) {
    return NULL_STR;
  }

  structs::string header = shader_preamble(editor_mode);
  char defineLine[1024] = {'\0'};
  for (int i = 0; i < compile_defines.size() && !is_made; ++i) {
    structs::pair<structs::string&, structs::string&> keyValPair =
      compile_defines.keyval(i);
    platf::snprintf(defineLine,
                    (int)sizeof(defineLine),
                    "#define %s %s \n",
                    keyValPair.first.cstr(),
                    keyValPair.second.cstr());
    header += defineLine;
  }

  structs::string out(header.getLength() + body.getLength() + 1);
  platf::strcpy(out.cstr(), header.cstr());
  _size bodyOff = header.getLength();
  if (bodyOff > 0 && header.cstr()[bodyOff - 1] != '\n' && body.getLength() > 0 &&
      body.cstr()[0] != '\n') {
    out.cstr()[bodyOff] = '\n';
    ++bodyOff;
  }
  platf::strcpy(out.cstr() + bodyOff, body.cstr());
  return out;
}

structs::string
load_shader_source_with_includes(const char* shader_file_path)
{
  if (shader_file_path == NULL) {
    return NULL_STR;
  }

  platf::file_ifc* shaderFile = platf::openFile(shader_file_path, "r");
  if (shaderFile == NULL) {
    return NULL_STR;
  }

  structs::list<structs::string> reccheck_list;
  structs::string dest = read_shader_source_file(shaderFile, reccheck_list);
  platf::discardFile(shaderFile);
  return dest;
}

}
