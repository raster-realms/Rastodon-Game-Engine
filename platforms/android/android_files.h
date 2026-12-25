#ifndef RASTODON_ANDROID_FILES_H_
#define RASTODON_ANDROID_FILES_H_

struct AAssetManager;

// The package's files (assets/) beside the program's own: a relative path is
// looked for in the program's own folder first (its saves), then in the package.
// The program needs nothing for it: the linker sends its fopen, stat, access,
// opendir, readdir and closedir here (--wrap, see CMakeLists.txt).
//
// assets/files.txt lists them, "size path" a line: the package can't tell its
// folders.
//
// For tests a computer can put files in the folder test_folder (the phone's
// Android/data/<package>/files/test, adb push): what is there is read in place of
// the package's, and test_folder/env.txt has environment variables, "NAME=value"
// a line. Without the folder nothing is looked for.
void android_files_init(AAssetManager* assets, const char* own_folder, const char* test_folder);

#endif
