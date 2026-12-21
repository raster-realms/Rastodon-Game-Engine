#ifndef ENGINE_DLL_H_
#define ENGINE_DLL_H_

// Goes before every global or static member that is used outside the engine: on
// Windows a program has to say so for variables, functions work without it. Only
// a build that has the engine linked into it statically says ENV_ENGINE_STATIC.
#if defined(_WIN32) && !defined(ENV_ENGINE_STATIC)
#define ENGINE_DATA __declspec(dllimport)
#else
#define ENGINE_DATA
#endif

#endif
