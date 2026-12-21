#ifndef ENGINE_OG_HELPERS_H_
#define ENGINE_OG_HELPERS_H_

#include "./structs.h"

namespace data {
namespace json {
class object;
}
}

structs::string
og_sidecar_directory(const structs::string& ogPath);

structs::string
og_resolve_storage_path(const og_file_binding& ogfilebinding,
                        const structs::string& ogfilename);

bool
og_file_exists(const og_file_binding& ogfilebinding,
               const structs::string& ogfilename);

bool
read_file_from_og(const og_file_binding& ogfilebinding,
                  const structs::string& ogfilename,
                  structs::string*& outpstr);

bool
write_file_to_og(const og_file_binding& ogfilebinding,
                 const structs::string& ogfilename,
                 structs::string* inputstr);

bool
write_pretty_json_to_og(const og_file_binding& ogfilebinding,
                        const structs::string& ogfilename,
                        const data::json::object& root);

#endif
