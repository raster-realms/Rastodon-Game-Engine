#include "./og_helpers.h"

#include "../../data/json/jsmnpp.h"

structs::string
og_sidecar_directory(const structs::string& ogPath)
{
  const _size len = ogPath.getLength();
  if (len > 5) {
    const char* c = ogPath.cstr();
    if (c[len - 5] == '.' && c[len - 4] == 'j' && c[len - 3] == 's' &&
        c[len - 2] == 'o' && c[len - 1] == 'n') {
      return ogPath.substr(0, len - 5);
    }
  }
  if (len > 3) {
    const char* c = ogPath.cstr();
    if (c[len - 3] == '.' && c[len - 2] == 'o' && c[len - 1] == 'g') {
      return ogPath.substr(0, len - 3);
    }
  }
  return ogPath;
}

structs::string
og_resolve_storage_path(const og_file_binding& ogfilebinding,
                        const structs::string& ogfilename)
{
  if (ogfilename == OG_ROOT_GRAPH_JSON) {
    return ogfilebinding.first;
  }
  return og_sidecar_directory(ogfilebinding.first) + "/" + ogfilename;
}

bool
og_file_exists(const og_file_binding& ogfilebinding,
               const structs::string& ogfilename)
{
  const structs::string filePath =
    og_resolve_storage_path(ogfilebinding, ogfilename);
  return platf::fileExists(filePath.cstr());
}

bool
read_file_from_og(const og_file_binding& ogfilebinding,
                  const structs::string& ogfilename,
                  structs::string*& outpstr)
{
  ASSERT(outpstr == NULL);
  const structs::string filePath =
    og_resolve_storage_path(ogfilebinding, ogfilename);
  if (!platf::fileExists(filePath.cstr())) {
    return false;
  }
  platf::file_ifc* fil_ = platf::openFile(filePath.cstr(), "r");
  res::stream* strm = new res::stream(fil_);
  strm->set_pos(0);
  outpstr = new structs::string(strm->size());
  strm->read_to_end<char>(outpstr->cstr());
  delete strm;
  discardFile(fil_);
  return true;
}

bool
write_file_to_og(const og_file_binding& ogfilebinding,
                 const structs::string& ogfilename,
                 structs::string* inputstr)
{
  ASSERT(inputstr != NULL);
  const structs::string filePath =
    og_resolve_storage_path(ogfilebinding, ogfilename);
  if (!platf::ensure_directory_for_file(filePath.cstr())) {
    return false;
  }
  platf::file_ifc* fil_ = platf::openFile(filePath.cstr(), "w");
  res::stream* strm = new res::stream(fil_);
  strm->set_pos(0);
  strm->write(inputstr->cstr(), sizeof(char), inputstr->getLength());
  delete strm;
  discardFile(fil_);
  return true;
}

bool
write_pretty_json_to_og(const og_file_binding& ogfilebinding,
                        const structs::string& ogfilename,
                        const data::json::object& root)
{
  structs::string jsonStr =
    data::json::serialize(root, data::json::serialization_args(' ', '\n'));
  jsonStr += '\n';
  return write_file_to_og(ogfilebinding, ogfilename, &jsonStr);
}
