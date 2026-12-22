// Makes the GLSL the GL backend reads from our Slang shaders:
//
//   shader_tool <slangc> <data folder> [<data folder> ...] [--hlsl <folder>]
//
// With --hlsl it also writes HLSL (shader model 5.0) for every one of them into
// that folder, under the same relative paths: "x.frag.hlsl" and, from Slang's
// reflection, "x.frag.json" with each uniform's name, offset and size in the
// shader's constant buffer and each texture's slot.
//
// "x.frag.slang" (or .vert.slang) gives "x.frag" beside it. A shader with
// compile defines says which sets of them it is used with, a line for each:
//
//   // variant: IS_INSTANCED
//   // variant: IS_INSTANCED GPU_SKIN_TEXTURE
//
// that give "x.frag+IS_INSTANCED", "x.frag+GPU_SKIN_TEXTURE+IS_INSTANCED" (the
// defines by the alphabet, see rend/shader_source_loader.cpp). What is another
// with ENV_MODE_DEBUG has a file for that as well.
//
// Slang puts the uniforms in a block and renames the varyings; here they get
// their own names back, as the engine sets and links them by name. The entry
// point is main(), its parameters (structs) have names without underscores,
// and shaders multiply vectors from the left: mul(v, matrix).
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#ifdef _WIN32
#define popen _popen
#define pclose _pclose
#endif

namespace fs = std::filesystem;

struct job
{
  fs::path root; // the data folder it is in
  fs::path source;
  std::vector<std::string> defines;
  std::string known; // all that the shader has variants for
};

static std::mutex s_log;
static std::atomic<int> s_failed(0);
static std::atomic<int> s_written(0);

static void
fail(const fs::path& source, const std::string& what)
{
  std::lock_guard<std::mutex> lock(s_log);
  std::cerr << source.generic_string() << ": " << what << "\n";
  ++s_failed;
}

static std::string
read_file(const fs::path& path)
{
  std::ifstream in(path, std::ios::binary);
  std::stringstream text;
  text << in.rdbuf();
  std::string out = text.str();
  out.erase(std::remove(out.begin(), out.end(), '\r'), out.end());
  return out;
}

static bool
starts(const std::string& line, const char* with)
{
  return line.rfind(with, 0) == 0;
}

static std::string
replace_all(std::string text, const std::string& what, const std::string& by)
{
  for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + by.size())) {
    text.replace(at, what.size(), by);
  }
  return text;
}

// What slangc gives to GLSL without a head (the engine adds that: version,
// precision).
static bool
to_engine_glsl(const std::string& from, bool vertex, std::string& out, std::string& error)
{
  static const std::regex varying("^(flat |noperspective )?(in|out) (\\w+) +(\\w+)((?:\\[\\d+\\])*);$");
  static const std::regex field("^[A-Za-z0-9]+_(.+)_\\d+$"); // pin_<name>_0
  static const std::regex out_field("^entryPointParam_main_(.+)_\\d+$");

  std::vector<std::pair<std::string, std::string>> renames;
  std::istringstream lines(from);
  std::string line, location, flat;
  bool in_params = false, in_block = false;
  std::string body;
  while (std::getline(lines, line)) {
    if (starts(line, "#version") || starts(line, "#extension") || starts(line, "layout(row_major)") ||
        starts(line, "layout(binding") || starts(line, "precision ")) {
      continue;
    }
    if (starts(line, "struct GlobalParams_")) {
      in_params = true;
      continue;
    }
    if (starts(line, "layout(std140) uniform block_GlobalParams_")) {
      in_block = true;
      continue;
    }
    if (in_params || in_block) {
      if (starts(line, "}")) {
        in_params = in_block = false;
      } else if (in_block && line != "{") {
        body += "uniform " + line.substr(line.find_first_not_of(" ")) + "\n";
      }
      continue;
    }
    const size_t loc = line.find("layout(location");
    if (loc != std::string::npos && line.find(';') == std::string::npos) {
      flat = line.substr(0, loc);
      location = line.substr(loc);
      continue;
    }
    std::smatch found;
    if (!location.empty() && std::regex_match(line, found, varying)) {
      const bool is_in = found[2] == "in";
      const std::string name = found[4];
      std::smatch part;
      std::string own = name;
      if (is_in) {
        if (!std::regex_match(name, part, field)) {
          error = "the input \"" + name + "\" is not in a struct";
          return false;
        }
        own = part[1];
      } else if (vertex) {
        if (!std::regex_match(name, part, out_field)) {
          error = "the output \"" + name + "\" is not in a struct";
          return false;
        }
        own = part[1];
      }
      const bool by_location = is_in == vertex; // attributes and targets
      body += flat + (by_location ? location + " " : std::string()) + found[1].str() + found[2].str() + " " +
              found[3].str() + " " + own + found[5].str() + ";\n";
      renames.push_back(std::make_pair(name, own));
      location.clear();
      flat.clear();
      continue;
    }
    if (!location.empty()) {
      error = "not understood: " + location + " " + line;
      return false;
    }
    if (line.empty() && (body.empty() || (body.size() > 1 && body[body.size() - 2] == '\n'))) {
      continue;
    }
    body += line + "\n";
  }

  body = replace_all(body, "globalParams_0.", "");
  body = replace_all(body, "gl_VertexIndex - gl_BaseVertex", "gl_VertexID");
  body = replace_all(body, "gl_InstanceIndex - gl_BaseInstance", "gl_InstanceID");
  for (size_t i = 0; i < renames.size(); ++i) {
    if (renames[i].first != renames[i].second) {
      body = std::regex_replace(body, std::regex("\\b" + renames[i].first + "\\b"), renames[i].second);
    }
  }
  const char* unknown[] = { "globalParams_", "gl_VertexIndex", "gl_InstanceIndex", "layout(std430",
                            "textureQueryLevels" };
  for (const char* word : unknown) {
    if (body.find(word) != std::string::npos) {
      error = std::string("the GLSL has \"") + word + "\", that the GL backend can't take";
      return false;
    }
  }
  out = body;
  return true;
}

static std::string s_hlsl_folder; // where the HLSL goes, empty: none

static bool
compile(const std::string& slangc,
        const std::string& includes,
        const job& j,
        bool debug,
        std::string& glsl,
        const fs::path* reflection = NULL) // given: HLSL, and its reflection there
{
  const std::string name = j.source.stem().string(); // x.frag
  const bool vertex = fs::path(name).extension() == ".vert";
  const bool hlsl = reflection != NULL;
  std::string command = "\"" + slangc + "\" \"" + j.source.string() + "\"" + includes +
                        " -entry main -stage " + (vertex ? "vertex" : "fragment") +
                        (hlsl ? " -target hlsl -profile sm_5_0" : " -target glsl -profile glsl_450") +
                        " -no-mangle -line-directive-mode none";
  if (hlsl) {
    command += " -reflection-json \"" + reflection->string() + "\"";
  }
  for (const std::string& define : j.defines) {
    command += " -D" + define + "=1";
  }
  if (debug) {
    command += " -DENV_MODE_DEBUG=1";
  }
  command += " 2>&1";
#ifdef _WIN32
  command = "\"" + command + "\""; // (cmd takes the outer ones away)
#endif
  FILE* pipe = popen(command.c_str(), "r");
  if (pipe == NULL) {
    fail(j.source, "slangc could not be started");
    return false;
  }
  std::string text;
  char part[4096];
  for (size_t got; (got = fread(part, 1, sizeof(part), pipe)) > 0;) {
    text.append(part, got);
  }
  const int code = pclose(pipe);
  text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
  const size_t head = text.find(hlsl ? "#pragma pack_matrix" : "#version");
  if (code != 0 || head == std::string::npos) {
    fail(j.source, "\n" + text);
    return false;
  }
  if (text.substr(0, head).find("warning") != std::string::npos) {
    std::lock_guard<std::mutex> lock(s_log);
    std::cerr << j.source.generic_string() << ":\n" << text.substr(0, head) << "\n";
  }
  if (hlsl) {
    glsl = "// made from " + j.source.filename().string() + " by shader_tool, change that one\n" + text.substr(head);
    return true;
  }
  std::string error;
  if (!to_engine_glsl(text.substr(head), vertex, glsl, error)) {
    fail(j.source, error);
    return false;
  }
  glsl = "// made from " + j.source.filename().string() + " by shader_tool, change that one\n// knows:" + j.known + "\n" + glsl;
  return true;
}

// (one that is the same already keeps its time)
static void
write_if_new(const fs::path& path, const std::string& text)
{
  if (fs::exists(path) && read_file(path) == text) {
    return;
  }
  std::ofstream out(path, std::ios::binary);
  out << text;
  ++s_written;
}

static void
make(const std::string& slangc, const std::string& includes, const job& j)
{
  std::string release, debug;
  if (!compile(slangc, includes, j, false, release) || !compile(slangc, includes, j, true, debug)) {
    return;
  }
  std::string file = (j.source.parent_path() / j.source.stem()).string();
  for (const std::string& define : j.defines) {
    file += "+" + define;
  }
  write_if_new(file, release);
  if (debug != release) {
    write_if_new(file + "+ENV_MODE_DEBUG", debug);
  } else {
    fs::remove(file + "+ENV_MODE_DEBUG");
  }

  if (s_hlsl_folder.empty()) {
    return;
  }
  // the same names under the HLSL folder: x.frag[+DEFINES][+ENV_MODE_DEBUG].hlsl
  // and .json; a debug one only where it differs
  const fs::path to = fs::path(s_hlsl_folder) / fs::relative(fs::path(file), j.root);
  std::error_code ignored; // (another thread may make the folder at the same time)
  fs::create_directories(to.parent_path(), ignored);
  for (int d = 0; d < 2; ++d) {
    const std::string base = to.string() + (d == 1 ? "+ENV_MODE_DEBUG" : "");
    const fs::path tmp = base + ".json.tmp";
    std::string hlsl;
    if (!compile(slangc, includes, j, d == 1, hlsl, &tmp)) {
      return;
    }
    const std::string reflection = read_file(tmp);
    fs::remove(tmp, ignored);
    if (d == 1 && fs::exists(to.string() + ".hlsl") && read_file(to.string() + ".hlsl") == hlsl) {
      fs::remove(base + ".hlsl", ignored);
      fs::remove(base + ".json", ignored);
      continue;
    }
    write_if_new(base + ".hlsl", hlsl);
    write_if_new(base + ".json", reflection);
  }
}

int
main(int argc, char** argv)
{
  if (argc < 3) {
    std::cerr << "shader_tool <slangc> <data folder> [<data folder> ...] [--hlsl <folder>]\n";
    return 1;
  }
  const std::string slangc = fs::path(argv[1]).make_preferred().string();
  // every folder's shaders: a shader of one may include those of another (a
  // game's, say, the engine's common/lib)
  std::vector<fs::path> folders;
  std::string includes;
  for (int a = 2; a < argc; ++a) {
    if (std::string(argv[a]) == "--hlsl" && a + 1 < argc) {
      s_hlsl_folder = fs::path(argv[++a]).make_preferred().string();
      continue;
    }
    folders.push_back(fs::path(argv[a]).make_preferred());
    includes += " -I \"" + (folders.back() / "shaders").string() + "\"";
  }

  std::vector<job> jobs;
  for (const fs::path& data : folders)
  for (const fs::directory_entry& entry : fs::recursive_directory_iterator(data)) {
    const fs::path path = entry.path();
    const std::string stage = path.stem().extension().string();
    if (path.extension() != ".slang" || (stage != ".frag" && stage != ".vert")) {
      continue;
    }
    std::vector<job> of_file(1, job{ data, path, {}, "" });
    std::set<std::string> known;
    std::istringstream lines(read_file(path));
    for (std::string line; std::getline(lines, line);) {
      if (starts(line, "// variant:")) {
        job j = { data, path, {}, "" };
        std::istringstream words(line.substr(11));
        for (std::string word; words >> word;) {
          j.defines.push_back(word);
          known.insert(word);
        }
        std::sort(j.defines.begin(), j.defines.end());
        of_file.push_back(j);
      }
    }
    for (job& j : of_file) {
      for (const std::string& define : known) {
        j.known += " " + define;
      }
      jobs.push_back(j);
    }
  }

  std::atomic<size_t> next(0);
  std::vector<std::thread> threads;
  const unsigned int count = std::max(1u, std::thread::hardware_concurrency());
  for (unsigned int t = 0; t < count; ++t) {
    threads.emplace_back([&]() {
      for (size_t i; (i = next++) < jobs.size();) {
        try {
          make(slangc, includes, jobs[i]);
        } catch (const std::exception& e) {
          fail(jobs[i].source, e.what());
        }
      }
    });
  }
  for (std::thread& thread : threads) {
    thread.join();
  }
  std::cout << jobs.size() << " shaders, " << s_written << " files changed, " << s_failed << " failed\n";
  return s_failed > 0 ? 1 : 0;
}
