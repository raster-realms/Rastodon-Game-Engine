#include "./base64.h"

namespace algo {

  char base64::encoding_table[64]=
  {
      'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H'
    , 'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P'
    , 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X'
    , 'Y', 'Z', 'a', 'b', 'c', 'd', 'e', 'f'
    , 'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n'
    , 'o', 'p', 'q', 'r', 's', 't', 'u', 'v'
    , 'w', 'x', 'y', 'z', '0', '1', '2', '3'
    , '4', '5', '6', '7', '8', '9', '+', '/'
  };
  char* base64::decoding_table= NULL;
  int base64::mod_table[3]= {0, 2, 1};

  char* base64::encode(
      const uint8* data
    , _size input_length
    , _size *output_length
  )
  {
    *output_length = 4 * ((input_length + 2) / 3);

    char* encoded_data = new char[*output_length];
    if(encoded_data == NULL) return NULL;

    for(int i = 0, j = 0; i < input_length;)
    {
      uint32 octet_a = i < input_length ? (unsigned char)data[i++] : 0;
      uint32 octet_b = i < input_length ? (unsigned char)data[i++] : 0;
      uint32 octet_c = i < input_length ? (unsigned char)data[i++] : 0;

      uint32 triple = (octet_a << 0x10) + (octet_b << 0x08) + octet_c;

      encoded_data[j++] = encoding_table[(triple >> 3 * 6) & 0x3F];
      encoded_data[j++] = encoding_table[(triple >> 2 * 6) & 0x3F];
      encoded_data[j++] = encoding_table[(triple >> 1 * 6) & 0x3F];
      encoded_data[j++] = encoding_table[(triple >> 0 * 6) & 0x3F];
    }

    for(int i = 0; i < mod_table[input_length % 3]; i++)
    {
      encoded_data[*output_length - 1 - i] = '=';
    }
    return encoded_data;
  }


  unsigned char* base64::decode(
      const int8* data
    , _size input_length
    , _size *output_length
  )
  {
    if (decoding_table == NULL)
    {
      decoding_table = new char[256];
      for (int i = 0; i < 64; i++) { decoding_table[(uint8)encoding_table[i]] = i; }
    }

    if (input_length % 4 != 0) return NULL;

    *output_length = input_length / 4 * 3;
    if (data[input_length - 1] == '=') (*output_length)--;
    if (data[input_length - 2] == '=') (*output_length)--;

    unsigned char *decoded_data = new unsigned char[*output_length];
    if (decoded_data == NULL) return NULL;

    for (int i = 0, j = 0; i < input_length;)
    {
      uint32 sextet_a = data[i] == '=' ? 0 & i++ : decoding_table[data[i++]];
      uint32 sextet_b = data[i] == '=' ? 0 & i++ : decoding_table[data[i++]];
      uint32 sextet_c = data[i] == '=' ? 0 & i++ : decoding_table[data[i++]];
      uint32 sextet_d = data[i] == '=' ? 0 & i++ : decoding_table[data[i++]];

      uint32 triple = (sextet_a << 3 * 6)
      + (sextet_b << 2 * 6)
      + (sextet_c << 1 * 6)
      + (sextet_d << 0 * 6);

      if (j < *output_length) decoded_data[j++] = (triple >> 2 * 8) & 0xFF;
      if (j < *output_length) decoded_data[j++] = (triple >> 1 * 8) & 0xFF;
      if (j < *output_length) decoded_data[j++] = (triple >> 0 * 8) & 0xFF;
    }

    return decoded_data;
  }

}