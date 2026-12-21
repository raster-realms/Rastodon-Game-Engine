#ifndef ENGINE_PLATF_PACKED_FILES_H_
#define ENGINE_PLATF_PACKED_FILES_H_

namespace platf {

class file_ifc;

// The files the engine can not do without (its shaders, the pipelines, the
// default font ...) are packed into the library by the build, see
// pack_files.cmake. They are read as if they were in the data folder, where a
// file that is really there comes first: fileExists and openFile look here when
// the disk has nothing.

// The data folder, before any of them is read.
void set_packed_files_dir(const char* dir);

bool packed_file_exists(const char* filename);

// NULL: it is not one of them, or the mode is not for reading.
file_ifc* open_packed_file(const char* filename, const char* mode);

}

#endif
