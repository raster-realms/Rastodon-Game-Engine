#ifndef ENGINE_UI_UI_H_
#define ENGINE_UI_UI_H_

#include "../ext.h"

#include "../platf.h"

#include <engine/rend/types.h>

#include "platforms/gles/common/shaders/shader.h"
#include "platforms/gles/common/texture.h"
#include "platforms/gles/common/texturefont.h"

#define UI_MAX_QUEUE_SIZE 128
#define UI_ATTR_BUFFERS_SiZE 3

namespace ui {

  class ui:
    public platf::display_hndl
  {
  public:

      static const float FONT_MIN_WHITESPACE_WIDTH;
      static const _size MAX_QUEUE_SIZE;//

      enum draw_mode
      {
        DRAWMODE_UNDETERMINED,//0
        DRAWMODE_SOLIDBOX,//1
        DRAWMODE_LINES,//2
        DRAWMODE_IMAGE,//3
        DRAWMODE_TEXT//4
      };

      enum text_align
      {
        TXTALIGN_LEFT,//0
        TXTALIGN_CENTER,//1
        TXTALIGN_RIGHT,//2
        TXTALIGN_JUSTIFY,//3
      };

      ui(gl::shader* shader, platf::display* display);
      ~ui();

      //display handler
      virtual void on_window_resize(const int winWidth, const int winHeight);

      //drawing API
      void drawBegin();
      void drawEnd();
      void bindFont(gl::texture_font* font);

      void bindImage(uint32 image);
      void unbindImage(uint32 image);

      void setUVs (
        const math::vec2& topLeft
        , const math::vec2& topRight
        , const math::vec2& bottomLeft
        , const math::vec2& bottomRight
      );
      
      void setBackgroundColor(const math::vec4& color);
      void setForegroundColor(const math::vec4& color);
      void setStrokeColor(const math::vec4& color);
      void setStrokeWidth(const float width);
      void setDrawAbsoluteBounds(const math::vec4& bounds);
      void resetStyle();

      bool m_force_render;

      void drawQuad(
        const math::vec2& size
        , const math::vec2& pos
        , const math::vec3& rot
        , const uint32 mode
      );

      class line_info {
      public:
        line_info():
          spaces_count(0)
          , words_width(0.0f)
          , text_width(0.0f)
          , white_space_w(0.0f)
        {}
        uint32 spaces_count;
        float words_width;
        float text_width;
        float white_space_w;
      };

      void preprocText(
        structs::string& text
        , const float W
        , const float h
        , const float lh
        , structs::list<line_info>& linesInfo
      );
      void drawString(
        const structs::string& text
        , const math::vec2& v0
        , const math::vec2& v1
        , text_align textAlignMode
        , const int h
        , const float lh= 1.25f
      );

      inline float getScreenDim(const uint32 dim) const { return (dim == 0)? m_screenWidth: m_screenHeight; }

    protected:

      inline void setActiveTextureUnit(const uint32 unit)
      {
        m_activeTextureUnit= unit;
        gl::shader::texsampler(
          m_shader->cached_uniform_loc(gl::UL_UI_TEX, "ui_tex"), unit);
      }
      inline uint32 getActiveTextureUnit() const { return m_activeTextureUnit; }

    private:

      void buildProtQuad();
      void drawQuad();

      //usefull
      bool m_drawBegun;

      //shader
      gl::shader* m_shader;
      uint32 m_activeTextureUnit;

      //fonts
      gl::texture_font* m_font;
      uint32 m_fontTextureUnit;
      
      uint32 m_image;

      //sizes
      int m_screenWidth, m_screenHeight;
      math::vec4 m_bounds;

      //matrices
      math::mat4 m_screenToNorm;

      //numerics
      float m_strokeWidth;

      //colors
      math::vec4 m_foregroundColor;
      math::vec4 m_strokeColor;
      math::vec4 m_backgroundColor;//[4];
      uint32 m_drawMode;//draw mode
      //math::vec2 m_uvs[4];

      void setDrawMode(const uint32 mode, bool passive=false);

      //vertex buff
      rend::BufferHandle m_vertexBufferObjects[UI_ATTR_BUFFERS_SiZE];
      rend::VertexLayoutHandle m_vertexArrayObject;

      //queued drawing
      _size curr_elem_index;
      _size curr_elem_size;
      bool quad_buff_changed;

      struct QUAD_
      {
        math::mat4 transf;
        math::vec4 uvs;
      };
      QUAD_ quads_buff[UI_MAX_QUEUE_SIZE];

      inline QUAD_& curr_quad() { return quads_buff[curr_elem_index]; }
      void drawQueuedQuads();

};

} // namespace ui
#endif
