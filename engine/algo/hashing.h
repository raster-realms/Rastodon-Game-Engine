#ifndef ENGINE_ALGO_HASHING_H_
#define ENGINE_ALGO_HASHING_H_

#include "../ext.h"

namespace algo {
namespace hashing {

// morton codes & z-curve indexing
uint32
morton_part1_by2(uint32 x);
uint32
morton_encode3(uint32 x, uint32 y, uint32 z);

// string hash functions
template<typename S>
_size
naive_hash(const S& key);
//_size naive_hash(const char* key);
//_size murmur_hash(const char* key);

}
}
#endif