#ifndef ENGINE_SCENE_VISUAL_DEBUG_FUNCTIONS_H_
#define ENGINE_SCENE_VISUAL_DEBUG_FUNCTIONS_H_

#include "../../../dll.h"
#include "../../../platf.h"
#include "./debuginstance.h"

namespace scene {

class scene;
class object;

namespace visual {
namespace debug {

#ifdef ENV_MODE_DEBUG
extern ENGINE_DATA math::vec4 debug_editor_params;
#endif

void
init_debug_visuals();
void
uninit_debug_visuals();
void
debug_draw();
// clears the frame's debug shapes, once they are drawn
void
end_frame();

void
draw_point(const math::vec3& pos,
           const float pntsize = 2.0f,
           bool xray = false,
           const math::vec4& color = cCOLOR_BLACK,
           debug_draw_flags draw_flags = debug_draw_flags::NONE);
void
draw_box(const math::basis& bas,
         const float pntsize = 2.0f,
         bool xray = false,
         const math::vec4& color = cCOLOR_BLACK);
void
draw_box(const math::vec3& vmin,
         const math::vec3& vmax,
         const float pntsize = 2.0f,
         bool xray = false,
         const math::vec4& color = cCOLOR_BLACK);
void
draw_basis(const math::basis& bas,
           const float pntsize = 2.0f,
           bool xray = false);
void
draw_line(const math::vec3& v1,
          const math::vec3& v2,
          const float pntsize = 2.0f,
          bool xray = false,
          const math::vec4& color = cCOLOR_BLACK,
          debug_draw_flags draw_flags = debug_draw_flags::NONE);
void
draw_line(const math::basis& bas,
          const math::vec3& v1,
          const math::vec3& v2,
          const float pntsize = 2.0f,
          bool xray = false,
          const math::vec4& color = cCOLOR_BLACK,
          debug_draw_flags draw_flags = debug_draw_flags::NONE);
void
draw_lines(const math::vec3* segments,
           int lineCount,
           const float pntsize = 2.0f,
           bool xray = false,
           const math::vec4& color = cCOLOR_BLACK);
void
draw_vec(const math::vec3& v1,
         const math::vec3& v2,
         const float pntsize = 2.0f,
         bool xray = false,
         const math::vec4& color = cCOLOR_BLACK);
void
draw_triangle(const math::vec3& v1,
              const math::vec3& v2,
              const math::vec3& v3,
              const math::basis& bas,
              const float pntsize = 2.0f,
              bool xray = false,
              const math::vec4& color = cCOLOR_BLACK);

// more complex shapes
// TODO: These should be implemented using geometries, and not through lines, to
// save on computation.
void
draw_circle(const math::basis& bas,
            const float rad,
            const int32 nsegm,
            const float pntsize,
            bool xray = false,
            const math::vec4& color = cCOLOR_BLACK);

void
draw_sphere(const math::basis& bas,
            const float rad,
            const int32 nsegm,
            const float pntsize,
            bool xray = false,
            const math::vec4& color = cCOLOR_BLACK);

void
draw_cone(const math::basis& bas,
          const float rad,
          const float height,
          const int32 nsegm,
          const float pntsize,
          bool xray = false,
          const math::vec4& color = cCOLOR_BLACK);

void
draw_cylinder(const math::basis& bas,
              const float rad,
              const float height,
              const int32 nsegm,
              const float pntsize,
              bool xray = false,
              const math::vec4& color = cCOLOR_BLACK);

void
draw_frustrum(const math::basis& bas,
                const float fovDeg,
                const float znear,
                const float zfar,
                const float pntsize,
                bool xray = false,
                const math::vec4& color = cCOLOR_BLACK);

void
draw_oriented_frustum(const math::vec3& pos,
                        const math::vec3& dir,
                        const math::vec3& right,
                        const math::vec3& up,
                        const float fovDeg,
                        const float znear,
                        const float zfar,
                        const float pntsize,
                        bool xray = false,
                        const math::vec4& color = cCOLOR_BLACK);

void
draw_ortho_frustrum(const math::basis& bas,
                    const float halfWidth,
                    const float halfHeight,
                    const float znear,
                    const float zfar,
                    const float pntsize,
                    bool xray = false,
                    const math::vec4& color = cCOLOR_BLACK);

} // namespace debug
} // namespace visual
} // namespace scene
#endif