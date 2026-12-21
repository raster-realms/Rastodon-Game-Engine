#include "./hashing.h"
#include "../math.h"
#include "../platf/functions.h"

#include "../structs/string.h"

namespace algo { namespace hashing {

  //morton codes & z-curve indexing
  uint32 morton_part1_by2(uint32 x)
  {
    x &= 0x000003ff;                  // x = ---- ---- ---- ---- ---- --98 7654 3210
    x = (x ^ (x << 16)) & 0xff0000ff; // x = ---- --98 ---- ---- ---- ---- 7654 3210
    x = (x ^ (x <<  8)) & 0x0300f00f; // x = ---- --98 ---- ---- 7654 ---- ---- 3210
    x = (x ^ (x <<  4)) & 0x030c30c3; // x = ---- --98 ---- 76-- --54 ---- 32-- --10
    x = (x ^ (x <<  2)) & 0x09249249; // x = ---- 9--8 --7- -6-- 5--4 --3- -2-- 1--0
    return x;
  }

  uint32 morton_encode3(uint32 x, uint32 y, uint32 z)
  {
    return (morton_part1_by2(z) << 2) + (morton_part1_by2(y) << 1) + morton_part1_by2(x);
  }

  //typedef char* chararr;
  //string hash functions
  _size naive_chars(char* key)
  {
    _size hash = 0;
    _size len= platf::strlen(key);
    for(; *key; key++)
      hash = (len-1)*hash + *key;
    return hash;
  }
  template<> _size naive_hash<structs::string>(const structs::string& key)
  {
    return naive_chars(key.cstr());
  }

  /*_size murmur_hash(const char* key)
  {
    return naive_hash(key);
    ASSERT(false);//not working!!!
    const unsigned int m = 0x5bd1e995;
    const int r = 24;

    unsigned int seed= math::rand() % 100;

    //initialize the hash to a 'random' value
    _size len= platf::strlen(key);
    unsigned int h = seed ^ len;

    //mix 4 bytes at a time into the hash
    //const unsigned char * data = (const unsigned char *)key;
    while(len >= 4)
    {
      unsigned int k = *(unsigned int *)key;

      k *= m; 
      k ^= k >> r; 
      k *= m; 
      
      h *= m; 
      h ^= k;


      key += 4;
      len -= 4;
    }
    
    //handle the last few bytes of the input array
    switch(len)
    {
    case 3: h ^= key[2] << 16;
    case 2: h ^= key[1] << 8;
    case 1: h ^= key[0];
            h *= m;
    };

    //do a few final mixes of the hash to ensure the last few
    //bytes are well-incorporated.
    h ^= h >> 13;
    h *= m;
    h ^= h >> 15;

    return h;
  }*/

} }