#ifndef XY_V17B_UTIL_H
#define XY_V17B_UTIL_H

#include <Arduino.h>

inline uint8_t volume_linear_loudness_fix(uint8_t volume)
{
  return volume;
}

inline void print_byte_array(const uint8_t *arr, size_t len, Print &out)
{
  for (size_t i = 0; i < len; i++)
  {
    if (arr[i] < 16)
      out.print('0');
    out.print(arr[i], HEX);
    if (i + 1 < len)
      out.print(' ');
  }
}

inline void println_byte_array(const uint8_t *arr, size_t len, Print &out)
{
  print_byte_array(arr, len, out);
  out.println();
}

#endif // XY_V17B_UTIL_H


