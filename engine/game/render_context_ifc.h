#ifndef ENGINE_GAME_RENDER_CONTEXT_IFC_H_
#define ENGINE_GAME_RENDER_CONTEXT_IFC_H_

#include "../ext.h"

namespace platf {
class display;
}

namespace scene {
class scene;
}

namespace ui {
class ui;
}

namespace gl {
class texture_font;
}

struct render_features
{
  bool shadows;
  bool deferred;
  bool screenspace;
  bool gi_probes;
  bool editor_pick;
};

class render_context_ifc
{
public:
  virtual ~render_context_ifc() {}

  virtual render_features features() const = 0;

  virtual void init(platf::display* display) = 0;
  virtual void uninit() = 0;

  virtual void render_frame(::scene::scene* scene, float dt, float t) = 0;

  virtual ::ui::ui* get_ui() = 0;
  virtual gl::texture_font* get_main_font() = 0;
  virtual uint32 screen_width() const = 0;
  virtual uint32 screen_height() const = 0;
};

#endif
