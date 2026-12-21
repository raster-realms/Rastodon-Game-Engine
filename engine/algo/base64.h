#ifndef ENGINE_ALGO_BASE64_H_
#define ENGINE_ALGO_BASE64_H_

#include "../dll.h"
#include "../ext.h"

namespace algo {

class base64
{
private:

  static ENGINE_DATA char encoding_table[64];
  static ENGINE_DATA char *decoding_table;
  static ENGINE_DATA int mod_table[3];

public:

  static char* encode(
      const uint8* data
    , _size input_length
    , _size *output_length
  );
  static uint8* decode(
      const int8* data
    , _size input_length
    , _size *output_length
  );

};

}
#endif