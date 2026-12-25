#ifndef ENGINE_STRUCTS_SORT_H_
#define ENGINE_STRUCTS_SORT_H_

#include "./list.h"

namespace structs {

// Sorts a list; items that are equal stay in the order they were in.
// less(a, b): a comes before b. room: a list to work in; keep it for the next
// time, so that nothing is allocated then.
template<typename T, typename LESS>
inline void
sort(list<T>& items, list<T>& room, const LESS& less)
{
  const _size count = items.size();
  if (count < 2) {
    return;
  }
  if (room.size() < count) {
    room.resize(count);
  }
  // sorted runs of 1, 2, 4, .. items, merged two by two
  T* from = items.data();
  T* to = room.data();
  for (_size run = 1; run < count; run *= 2) {
    for (_size start = 0; start < count; start += run * 2) {
      const _size middle = start + run < count ? start + run : count;
      const _size end = start + run * 2 < count ? start + run * 2 : count;
      _size a = start, b = middle;
      for (_size i = start; i < end; ++i) {
        const bool second = a == middle || (b < end && less(from[b], from[a]));
        to[i] = second ? from[b++] : from[a++];
      }
    }
    T* last = from;
    from = to;
    to = last;
  }
  if (from != items.data()) {
    for (_size i = 0; i < count; ++i) {
      items[i] = from[i];
    }
  }
}

} // namespace structs
#endif
