#include "./functions.h"

namespace structs {

  const structs::list<structs::string> explode(const structs::string& s, const char& c)
  {
    _size npntr_= 0;
    _size homeptr_= 0;
    structs::list<structs::string> res_;

    for(_size chi_= 0; chi_< s.getLength(); chi_++)
    {
      char n= s.cstr()[chi_];
      if(n != c) { npntr_++; }
      else if(n == c && npntr_ != 0)
      {
        structs::string substr_= structs::string(npntr_, '\0');
        platf::strncpy(substr_.cstr(), s.cstr()+homeptr_*sizeof(char), npntr_);
        res_.push_back(substr_);

        homeptr_+= npntr_+1;
        npntr_= 0;
      }
    }
    if(npntr_ != 0)
    {
      structs::string substr_= structs::string(npntr_, '\0');
      platf::strncpy(substr_.cstr(), s.cstr()+homeptr_*sizeof(char), npntr_);
      res_.push_back(substr_);
    }

    return res_;
  }

}

