#include "../math.h"
#include "./vertex.h"

namespace ui {
  
  pivot::pivot(pivot::hdir hdir, pivot::vdir vdir):
    horDir(hdir)
    , vertDir(vdir)
  {}

  vertex::vertex(const math::vec3& v):
    vert(v)
    , computed(false)
  {}

  pos::pos():
    ::ui::vertex(math::vec3(0.0f, 0.0f, 0.0f))
    , pivot(::ui::pivot(::ui::pivot::HLEFT, ::ui::pivot::VTOP))    
  {
    func[0]= func[1]= ::ui::pos::FUNC_AFTER;
  }
  pos::pos(const math::vec3& v, const ::ui::pivot& piv):
    ::ui::vertex(v)
    , pivot(piv)
  {
    func[0]= func[1]= ::ui::pos::FUNC_AFTER;
  }

  bool pos::funcReqNeighbInfo(const pos_func func)
  {
    ASSERT(func< 3);
    if(func == pos::FUNC_AFTER) return true;
    return false;
  }

  void pos::compute(
    const uint32 dim
    , const float computedSize
    , const float parentComputedPos
    , const float parentComputedSize
    , const float accumNeighSize
  )
  {
    ASSERT(dim<2);
    computedVert[dim]= pos::computePos(
      func[dim]
      , vert[dim]
      , ::ui::pivot::computePivotCoeff((dim == 0)? (uint32)pivot.horDir: (uint32)pivot.vertDir)
      , computedSize
      , parentComputedPos
      , parentComputedSize
      , accumNeighSize
    );
    computed= true;
  }

  float pos::computePos(
    const pos_func func
    , const float input
    , const float pivotCoeff
    , const float computedSize
    , const float parentComputedPos
    , const float parentComputedSize
    , const float accumNeighbourSize
  )
  {
    float offset= -1*(pivotCoeff*computedSize)+parentComputedPos;
    switch(func)
    {
      case pos::FUNC_PIXEL:
        return input+offset;
      case pos::FUNC_PERCENT:
        return ((input/100.0f)*parentComputedSize)+ offset;
      case pos::FUNC_AFTER:
        return accumNeighbourSize+ offset;
      default:
        ASSERT(false);// no such pos func
      break;
    }

    return -1.0f;
  }

  size::size():
    ::ui::vertex(math::vec3(0.0f, 0.0f, 0.0f))
  {
    func[0]= func[1]= ::ui::size::FUNC_AUTO;
  }
  size::size(const math::vec3& v):
    ::ui::vertex(v)
  {
    func[0]= func[1]= ::ui::size::FUNC_AUTO;
  }

  bool size::isStaticFunc(const size_func func)
  {
    ASSERT(func< 3);
    if(func == size::FUNC_AUTO) return false;
    return true;
  }

  void size::compute(
    const uint32 dim
    , const float parentComputedSize
    , const float staticComputedSize
    , const float autoNeighbCount
  )
  {
    ASSERT(dim< 2);
    computedVert[dim]= size::computeSize(
      func[dim]
      , vert[dim]
      , parentComputedSize
      , staticComputedSize
      , autoNeighbCount
    );
    computed= true;
  }

  float size::computeSize(
      const size_func func
      , const float input
      , const float parentComputedSize
      , const float staticComputedSize
      , const float autoNeighbCount
    )
    {
      switch(func)
      {
        case size::FUNC_PIXEL:
          return input;
        case size::FUNC_PERCENT:
          return (input/100.0f)*parentComputedSize;
        case size::FUNC_AUTO:
          return (parentComputedSize-staticComputedSize)/autoNeighbCount;
        default:
          ASSERT(false);
        break;
      }

      return -1.0f;
    }
}