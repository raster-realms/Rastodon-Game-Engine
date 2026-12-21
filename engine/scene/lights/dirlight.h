/*
#ifndef ENGINE_SCENE_DIRLIGHT_H_
#define ENGINE_SCENE_DIRLIGHT_H_

#include "../../math.h"

namespace scene {

  class dir_light
  {
  public:
    dir_light(
        const math::vec3& pos
      , const math::vec3& dir
      , const float lwidth, const float lheight
      , const float znear, const float zfar
    );
    virtual ~dir_light();

    const math::mat4 getViewMatrix() const;
    const math::mat4 getProjectionView() const;
    const math::mat4 getProjection() const;

    void setPos(const math::vec3& pos);
    void setDir(const math::vec3& dir);

    inline const math::vec3 pos() const { return m_pos; }

  private:

    void recomputeMatrices();

    //projection params
    math::mat4 m_projection;
    math::mat4 m_view;
    float m_width, m_height, m_znear, m_zfar;

    //world space params
    math::vec3 m_pos, m_dir, m_up;
  };

}

#endif
*/