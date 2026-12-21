#ifndef ENGINE_UI_VERTEX_H_
#define ENGINE_UI_VERTEX_H_

#include "../macros.h"
#include "../ext.h"
#include "../math.h"

namespace ui {
  
  class pivot
  {
  public:
    enum hdir{
      HLEFT, HCENTER, HRIGHT
    };
    enum vdir{
      VTOP, VMIDDLE, VBOTTOM
    };

    pivot(pivot::hdir hdir, pivot::vdir vdir);

    hdir horDir;
    vdir vertDir;

    static float computePivotCoeff(uint32 coeff){
      ASSERT(coeff< 3);
      return (float)(coeff)*0.5f;
    }
  };

  class vertex
  {
  public:
    friend class control;
    vertex(const math::vec3& v);

    math::vec3 vert;
    math::vec3 computedVert;
    inline bool isComputed() const { return computed; }
  protected:
    bool computed;
  };
  
  class pos: public vertex
  {
  public:
    enum pos_func {
      FUNC_PIXEL
      , FUNC_PERCENT
      , FUNC_AFTER
    };

    pos();
    pos(const math::vec3& v, const ::ui::pivot& piv);

    ::ui::pivot pivot;
    pos_func func[2];

    static bool funcReqNeighbInfo(const pos_func func);

    void compute(
      const uint32 dim
      , const float computedSize =0
      , const float parentComputedPos= 0
      , const float parentComputedSize =0
      , const float accumNeighSize =0
    );

    static float computePos(
      const pos_func func
      , const float input
      , const float pivotCoeff
      , const float computedSize =0
      , const float parentComputedPos= 0
      , const float parentComputedSize =0
      , const float accumNeighbourSize =0
    );
  };

  class size: public vertex
  {
  public:
    enum size_func {
      FUNC_PIXEL
      , FUNC_PERCENT
      , FUNC_AUTO
    };

    size();
    size(const math::vec3& v);

    size_func func[2];

    void compute(
      const uint32 dim
      , const float parentComputedSize=0
      , const float staticComputedSize=0
      , const float autoNeighbCount=0
    );

    static bool isStaticFunc(const size_func func);

    static float computeSize(
      const size_func func
      , const float input
      , const float parentComputedSize=0
      , const float staticComputedSize=0
      , const float autoNeighbCount=0
    );
  };
}
#endif