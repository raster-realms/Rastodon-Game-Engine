/*
#include "./dirlight.h"

namespace scene {

  /*
    , daylight(::scene::dir_light(math::vec3(18, 18, 18),
                             cGLOBAL_VEC_FORWARD,
                             30.0f,
                             30.0f,
                             0.1f,
                             100.0f))
  *

  dir_light::dir_light(
      const math::vec3& pos
    , const math::vec3& dir
    , const float lwidth, const float lheight
    , const float znear, const float zfar
  ):
      m_pos(pos)
    , m_dir(dir)
    , m_width(lwidth), m_height(lheight)
    , m_znear(znear), m_zfar(zfar)
  {
    ASSERT(m_width > 0.0f && m_height > 0.0f);
    ASSERT(znear< zfar);
    m_projection= math::mat4(
        -m_width*0.5f, m_width*0.5f
      , -m_height*0.5f , m_height*0.5f
      , znear, zfar
    );

    recomputeMatrices();
  }

  dir_light::~dir_light(){}

  const math::mat4 dir_light::getProjectionView() const {
    return m_projection * m_view;
  }
  const math::mat4 dir_light::getViewMatrix() const {
    return m_view;
  }
  const math::mat4 dir_light::getProjection() const {
    return m_projection;
  }

  void dir_light::setPos(const math::vec3& pos) { m_pos= pos;
recomputeMatrices(); } void dir_light::setDir(const math::vec3& dir) { m_dir=
dir; recomputeMatrices(); }


  void dir_light::recomputeMatrices()
  {
    ASSERT(m_dir.length2()> cEPS_E5);
    math::vec3 up_= cGLOBAL_VEC_UP;//TODO: maybe make more general, using the
look at transform math::vec3 right_= up_.cross(m_dir).normal(); up_=
m_dir.cross(right_).normal(); ASSERT(right_.dot(m_dir)< cEPS_E4);
    //view transform
    math::mat4 view_;
    view_.identity();
    view_.offset()  = math::vec4(m_pos, 1.0f);
    view_.right()   = math::vec4(-right_, 0.0f);
    view_.up()      = math::vec4(up_, 0.0f);
    view_.dir()     = math::vec4(-m_dir, 0.0f);
    m_view= view_.inverse();

    //projection
    //m_projection= ... // const for now
  }

}
*/