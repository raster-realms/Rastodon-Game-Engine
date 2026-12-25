#ifndef ENGINE_PLATF_FUNCS_H_
#define ENGINE_PLATF_FUNCS_H_

#include "../ext.h"
// #include "./abstrfile.h"

namespace platf {

class file_ifc;

// TIMMING

// returns the current time in miliseconds
unsigned int
get_ticks();

// output
#if defined(_WIN32) && defined(ERROR)
#undef ERROR
#endif
enum log_type
{
  NOTICE,
  WARNING,
  SUCCESS,
  ERROR,
  FATAL,
};
void
log(const char* message, platf::log_type messtype);
// also writes the log into this file, made anew (NULL or "": no file);
// false if it can't be made, or on the web
bool
set_log_file(const char* path);
// void err(const char* message);

// convertions
float
stof(const char* str);
float
stof(const char* str, _size& outi);
double
stod(const char* str);
double
stod(const char* str, _size& outi);
// older standart compliant alternative for impl:
// http://www.cplusplus.com/reference/cstdio/sscanf/

// memory
void*
memcpy(void* destination, const void* source, const _size size);
void*
memset(void* ptr, int val, const _size size);

// strings
void
sprintf(char* out, const char* format, ...);
void
snprintf(char* out, uint32 maxlen, const char* format, ...);

char*
strcpy(char* destination, const char* source);
char*
strncpy(char* destination, const char* source, const _size count);
int
strlen(const char* string);
void
concat(const char* a, const char* b, char* dest = NULL);
int
strcmp(const char* a, const char* b);
int
stricmp(const char* a, const char* b);
int
strncmp(const char* a, const char* b, const _size count);
_size
str_find(const char* needle, const char* haystack, const _size from = 0);
_size
str_find_rght(const char* needle,
             const char* haystack,
             const _size from_right = 0);

// files
// void saveFile(const char* filename, const void *data, const _size size, bool
// isBinary);
bool
fileExists(const char* filename);
bool
ensure_directory_exists(const char* path);
bool
ensure_directory_for_file(const char* filePath);
// paths: what the system writes between folders, whether it takes A.txt and
// a.txt for one file, and whether a path is a whole one (/a, C:\a)
char
path_separator();
bool
paths_ignore_case();
bool
is_absolute_path(const char* path);
bool
file_modification_time(const char* filename, int64* out_mtime_seconds);
// folders: calls entry for each file and folder in it, but not for . and ..;
// false if it can't be read
struct folder_entry
{
  const char* name;
  bool is_folder;
  int64 size;
  int64 modified; // in seconds, as file_modification_time's
};
typedef void (*folder_entry_function)(const folder_entry& entry, void* user);
bool
list_folder(const char* path, folder_entry_function entry, void* user);
bool
is_folder(const char* path);
// the one the program was started in; "" if it isn't known
void
current_folder(char* out, uint32 out_size);
platf::file_ifc*
openFile(const char* filename, const char* mode);
void
discardFile(platf::file_ifc* file);

// platf
void
printgl();
// stops in the debugger, where there is one
void
debug_break();

}

#endif
