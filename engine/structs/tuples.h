#ifndef ENGINE_STRUCTS_PAIR_H_
#define ENGINE_STRUCTS_PAIR_H_

#include "./string.h"

namespace structs {

  template<typename T> class weighted
  {
  public:
    inline weighted(): weight(0.0) {}
    inline weighted(const T& ctx, double wght): context(ctx), weight(wght) {}
    inline weighted(const weighted& oth): context(oth.context), weight(oth.weight) {}

    virtual ~weighted(){}

    inline bool operator == (const weighted &oth) const { return context == oth.context; }
    inline bool operator != (const weighted &oth) const { return context != oth.context; }

    inline bool operator > (const weighted &oth) const { return weight > oth.weight; }
    inline bool operator >= (const weighted &oth) const { return weight >= oth.weight; }
    inline bool operator < (const weighted &oth) const { return weight < oth.weight; }
    inline bool operator <= (const weighted &oth) const { return weight <= oth.weight; }

    T context;
    double weight;
  };

  template<typename T, typename S> class pair
  {
  public:
    pair() {}
    pair(const T& fst, const S& sec): first(fst), second(sec) {}
    pair(const pair& oth): first(oth.first), second(oth.second) {}

    virtual ~pair() {}
    T first;
    S second;

    inline bool operator == (const pair &oth) const { return first == oth.first && second == oth.second; }
    inline bool operator != (const pair &oth) const { return !((*this) == oth); }
  };

  template<typename T, typename S, typename U> class triple
  {
  public:
    triple() {}
    triple(const T& fst, const S& sec, const U& thrd): first(fst), second(sec), third(thrd) {}
    triple(const triple& oth): first(oth.first), second(oth.second), third(oth.third) {}
    virtual ~triple() {}
    T first;
    S second;
    U third;

    inline bool operator == (const triple &oth) const { return first == oth.first && second == oth.second && third == oth.third; }
    inline bool operator != (const triple &oth) const { return !((*this) == oth); }
  };

}
#endif