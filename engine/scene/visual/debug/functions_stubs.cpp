#ifndef ENV_MODE_DEBUG

#include "./functions.h"

// without debug these draw nothing, so that who calls them needs no check

namespace scene {
namespace visual {
namespace debug {

void
draw_point(const math::vec3&, const float, bool, const math::vec4&, debug_draw_flags)
{
}

void
draw_basis(const math::basis&, const float, bool)
{
}

void
draw_line(const math::basis&,
          const math::vec3&,
          const math::vec3&,
          const float,
          bool,
          const math::vec4&,
          debug_draw_flags)
{
}

void
draw_lines(const math::vec3*, int, const float, bool, const math::vec4&)
{
}

void
draw_vec(const math::vec3&, const math::vec3&, const float, bool, const math::vec4&)
{
}

void
draw_triangle(const math::vec3&,
              const math::vec3&,
              const math::vec3&,
              const math::basis&,
              const float,
              bool,
              const math::vec4&)
{
}

void
draw_circle(const math::basis&, const float, const int32, const float, bool, const math::vec4&)
{
}

void
draw_cone(const math::basis&,
          const float,
          const float,
          const int32,
          const float,
          bool,
          const math::vec4&)
{
}

void
draw_cylinder(const math::basis&,
              const float,
              const float,
              const int32,
              const float,
              bool,
              const math::vec4&)
{
}

void
draw_box(const math::basis&,
         const float,
         bool,
         const math::vec4&)
{
}

void
draw_box(const math::vec3&,
         const math::vec3&,
         const float,
         bool,
         const math::vec4&)
{
}

void
draw_line(const math::vec3&,
          const math::vec3&,
          float,
          bool,
          const math::vec4&,
          debug_draw_flags)
{
}

void
draw_sphere(const math::basis&,
            float,
            int,
            float,
            bool,
            const math::vec4&)
{
}

void
draw_frustrum(const math::basis&,
              float,
              float,
              float,
              float,
              bool,
              const math::vec4&)
{
}

void
draw_oriented_frustum(const math::vec3&,
                      const math::vec3&,
                      const math::vec3&,
                      const math::vec3&,
                      float,
                      float,
                      float,
                      float,
                      bool,
                      const math::vec4&)
{
}

void
draw_ortho_frustrum(const math::basis&,
                    float,
                    float,
                    float,
                    float,
                    float,
                    bool,
                    const math::vec4&)
{
}

} // namespace debug
} // namespace visual
} // namespace scene

#endif
