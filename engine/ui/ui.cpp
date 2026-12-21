#include "../3rdparty/stb/stb_image.h"
#include "../3rdparty/stb/stb_truetype.h"

#include "../platf.h"

#include "./ui.h"

#include <engine/rend/rend.h>

namespace ui {

const float ui::FONT_MIN_WHITESPACE_WIDTH = 3.0f;
const _size ui::MAX_QUEUE_SIZE = UI_MAX_QUEUE_SIZE;

ui::ui(gl::shader* shader, platf::display* display)
  : platf::display_hndl(display)
  , m_fontTextureUnit(0)
  , m_shader(shader)
  , m_font(NULL)
  , m_image(cNPOS32)
  , m_drawBegun(false)
  , m_activeTextureUnit(0)
  , curr_elem_index(0)
  , curr_elem_size(0)
  , quad_buff_changed(false)
  , m_force_render(false)
  , m_drawMode(ui::DRAWMODE_UNDETERMINED)

  , m_strokeWidth(0.0f)
{
  // initial screen space computes
  ASSERT(display != NULL);
  m_screenWidth = display->width();
  m_screenHeight = display->height();
  m_screenToNorm = math::mat4(0, m_screenWidth, 0, m_screenHeight, -1, 4);

  // build prot quad
  buildProtQuad();
}

ui::~ui()
{
  rend::context_ifc* ctx = rend::context();
  if (ctx != NULL) {
    ctx->delete_buffers(UI_ATTR_BUFFERS_SiZE, m_vertexBufferObjects);
    rend::VertexLayoutHandle layout = m_vertexArrayObject;
    ctx->delete_vertex_layouts(1, &layout);
  }
}

// display handler
void
ui::on_window_resize(const int winWidth, const int winHeight)
{
  drawQueuedQuads();
  // recompute screen space stuff
  m_screenWidth = winWidth;
  m_screenHeight = winHeight;
  m_screenToNorm = math::mat4(0, m_screenWidth, 0, m_screenHeight, -1, 4);
}

// drawing API
void
ui::drawBegin()
{
  rend::context_ifc* ctx = rend::context();
  ctx->set_blend(true);
  ctx->set_blend_func(rend::blend_factor::BLEND_SRC_ALPHA,
                      rend::blend_factor::BLEND_ONE_MINUS_SRC_ALPHA);
  ctx->set_blend_color(1.0f, 1.0f, 1.0f, 1.0f);
  ctx->set_color_mask(true, true, true, true);

  // disable depth buffer
  ctx->set_depth_test(false);

  // bind shader
  m_shader->set_active_program(gl::shader_program::PROGRAM_RENDERPASS);
  m_shader->active_program()->use();

  // init uvs
  setUVs(
    math::vec2(0, 0), math::vec2(1, 0), math::vec2(0, 1), math::vec2(1, 1));
  // init draw mode
  setDrawMode(ui::DRAWMODE_UNDETERMINED);

  // reset draw state
  resetStyle();

  // bind vertex data
  rend::context()->bind_vertex_layout(m_vertexArrayObject);

  m_drawBegun = true;
};

void
ui::setDrawMode(const uint32 mode, bool passive)
{
  if (m_drawMode == mode)
    return;

  if (!passive)
    drawQueuedQuads();
  m_drawMode = mode;

  gl::shader::uniform1i(
    m_shader->cached_uniform_loc(gl::UL_UI_DRAW_MODE, "draw_mode"), mode);
}

void
ui::resetStyle()
{

  // reset colors
  setBackgroundColor(math::vec4(0.0f, 0.0f, 0.0f, 0.0f));
  setForegroundColor(math::vec4(1.0f, 1.0f, 1.0f, 1.0f));
  setStrokeColor(math::vec4(0.0f, 0.0f, 0.0f, 0.0f));

  // reset numerics
  setStrokeWidth(0.0f);

  // reset bounds
  setDrawAbsoluteBounds(math::vec4(0.0f, 0.0f, m_screenWidth, m_screenHeight));
}

void
ui::drawEnd()
{
  drawQueuedQuads(); // draw remaining queued elements

  // unbind quad
  rend::context()->bind_vertex_layout(0);

  // unbind font
  if (m_font != NULL) {
    m_font->unbind(m_fontTextureUnit);
  }

  rend::context()->set_depth_test(true);
  m_drawBegun = false;
}

void
ui::bindFont(gl::texture_font* font)
{
  drawQueuedQuads(); // draw queued elements

  if (m_font != NULL)
    m_font->unbind(m_fontTextureUnit);
  m_font = font;
  m_font->bind(m_fontTextureUnit);
}

void
ui::bindImage(uint32 image)
{
  drawQueuedQuads(); // draw queued elements

  if (m_font != NULL)
    m_font->unbind(m_fontTextureUnit);
  m_image = image;
  if (m_image == cNPOS32)
    return;

  ASSERT(m_fontTextureUnit < gl::texture::MAX_TEXTURE_UNITS);
  rend::context()->active_texture(m_fontTextureUnit);
  rend::context()->bind_texture_2d(image);
}

void
ui::unbindImage(uint32 image)
{
  if (m_image != NULL) {
    m_image = NULL;
  }
  if (m_font != NULL)
    m_font->bind(m_fontTextureUnit);
}

void
ui::setUVs(const math::vec2& topLeft,
           const math::vec2& topRight,
           const math::vec2& bottomLeft,
           const math::vec2& bottomRight)
{
  ASSERT(m_shader != NULL);

  curr_quad().uvs = math::vec4(topLeft, bottomRight);
};

void
ui::setForegroundColor(const math::vec4& color)
{
  if (color == m_foregroundColor)
    return;
  drawQueuedQuads(); // draw queued elements

  ASSERT(m_shader != NULL);

  m_foregroundColor = color;
  gl::shader::uniform4f(
    m_shader->cached_uniform_loc(gl::UL_UI_COL_FORE, "col_foreground"), color);
}

void
ui::setBackgroundColor(const math::vec4& color)
{
  if (color == m_backgroundColor)
    return;
  drawQueuedQuads(); // draw queued elements

  ASSERT(m_shader != NULL);

  m_backgroundColor = color;
  gl::shader::uniform4f(
    m_shader->cached_uniform_loc(gl::UL_UI_COL_BACK, "col_background"), color);
}

void
ui::setStrokeColor(const math::vec4& color)
{
  if (color == m_strokeColor)
    return;
  drawQueuedQuads(); // draw queued elements

  ASSERT(m_shader != NULL);

  m_strokeColor = color;
  gl::shader::uniform4f(
    m_shader->cached_uniform_loc(gl::UL_UI_COL_STROKE, "col_stroke"), color);
}

void
ui::setStrokeWidth(const float width)
{
  if (m_strokeWidth == width)
    return;
  drawQueuedQuads(); // draw queued elements

  m_strokeWidth = width;
  rend::context()->set_line_width(1.0f);
}

void
ui::setDrawAbsoluteBounds(const math::vec4& bounds)
{
  if (bounds == m_bounds)
    return;
  drawQueuedQuads(); // draw queued elements

  m_bounds = bounds;
  gl::shader::uniform4f(
    m_shader->cached_uniform_loc(gl::UL_UI_BOUNDS, "bounds2d"), m_bounds);
}

void
ui::drawQuad(const math::vec2& size,
             const math::vec2& pos,
             const math::vec3& rot,
             const uint32 mode)
{
  ASSERT(m_drawBegun);
  math::mat4 trt;
  trt.identity();
  trt.translate(math::vec3(
    size.x / 2.0f + pos.x, (m_screenHeight - pos.y) - size.y / 2.0f, 0));

  trt.scale(math::vec3(size.x / 2, size.y / 2, 1));

  if (rot.x > 0.0f)
    trt.rotateX(rot.x);
  if (rot.y > 0.0f)
    trt.rotateY(rot.y);
  if (rot.z > 0.0f)
    trt.rotateZ(rot.z);

  // m_shader->uniform16f("transform", (m_screenToNorm)*trt);
  curr_quad().transf = (m_screenToNorm)*trt;

  setDrawMode(mode);
  drawQuad();
}

void
ui::preprocText(structs::string& text,
                const float W,
                const float h,
                const float lh,
                structs::list<line_info>& linesInfo)
{
  char* text__ = text.cstr();
  char* lastspace__ = NULL;

  math::vec2 O__ = math::vec2(0.0f, 0.0f);
  float W___ = W - O__.x;
  float l_ = O__.x, t_ = O__.y;
  float H_ = m_font->getBakedHeight();
  line_info* lineInfo__ = linesInfo.push_back(line_info());

  float last_l_ = O__.x;
  bool wordstart__ = true;

  float last_r_ = O__.x;

  while (*text__ != 0) {
    if (*text__ >= 32 && *text__ < 128) {
      stbtt_aligned_quad q;
      stbtt_GetBakedQuad(m_font->getCData(),
                         m_font->getWidth(),
                         m_font->getHeight(),
                         *text__ - 32,
                         &l_,
                         &t_,
                         &q,
                         1);

      float h__ = 0.0f, t__ = 0.0f, w__ = 0.0f, l__ = 0.0f;

      if (q.x1 - q.x0 > cEPS_E4 && q.y1 - q.y0 > cEPS_E4) {
        h__ = ((q.y1 - q.y0) / H_) * h;
        w__ = ((q.x1 - q.x0) / (q.y1 - q.y0)) * h__;
      }

      t__ = ((q.y0) / H_) * h;
      l__ = math::fabs(q.y0) > cEPS_E4 ? (q.x0 / q.y0) * t__ : 0.0f;

      if (*text__ == ' ') {
        lineInfo__->spaces_count++;
        wordstart__ = true;
        last_r_ = l_;
      } else {
        if (wordstart__ == true) {
          wordstart__ = false;
          last_l_ = l__;
        }
      }

      float rightfront = l__ + w__;

      if (*(text__ + 1) == 0 || *(text__ + 1) == ' ') {
        float wwidth = (rightfront - last_l_);
        if (rightfront >= W) {
          if (lastspace__ != NULL) {
            *lastspace__ = '\n';
            lineInfo__->spaces_count--;
          }
          lineInfo__->white_space_w = (lineInfo__->spaces_count > 0)
                                        ? ((W___ - lineInfo__->words_width) /
                                           ((float)lineInfo__->spaces_count))
                                        : FONT_MIN_WHITESPACE_WIDTH;
          lineInfo__ = linesInfo.push_back(line_info());
          wordstart__ = true;
          l_ -= last_r_;
          last_l_ = O__.x;
          t_ += h * lh;

          lineInfo__->text_width = wwidth;
          rightfront = wwidth;
        } else {
          lineInfo__->text_width = rightfront;
        }

        if (*(text__ + 1) != 0) {
          lastspace__ = text__ + 1;
        }

        lineInfo__->words_width += wwidth;
      }
    } else if (*text__ == '\n') // new line
    {
      lineInfo__->white_space_w = (lineInfo__->spaces_count > 0)
                                    ? ((W___ - lineInfo__->words_width) /
                                       ((float)lineInfo__->spaces_count))
                                    : 0.0f;
      lineInfo__ = linesInfo.push_back(line_info());
      l_ = O__.x;
      t_ += h * lh;
      last_l_ = O__.x;
      wordstart__ = true;
    }
    ++text__;
  }
}

void
ui::drawString(const structs::string& text,
               const math::vec2& v0,
               const math::vec2& v1,
               text_align textAlignMode,
               const int h,
               const float lh)
{
  ASSERT(m_drawBegun); // alert if function is called outside of ui drawing
                       // scope

  int lastActiveTexUnit = m_activeTextureUnit; // save last active texture
  setActiveTextureUnit(m_fontTextureUnit);

  structs::string dubl_ = text;
  structs::list<line_info> linesInfo__;
  float W__ = (v1.x - v0.x);
  preprocText(dubl_, W__, h, lh, linesInfo__);

  char* text__ = dubl_.cstr();

  float H_ = m_font->getBakedHeight();
  const float scale = (float)h / H_;
  float l_ = v0.x;
  float t_ = v0.y + lh * (float)h;
  float lineX = v0.x;
  float lineY = t_;
  float last_l_ = l_;

  text__ = dubl_.cstr();
  int li__ = 0; // line itterator

  while (*text__ != 0) {
    if (*text__ >= 32 && *text__ < 128) {
      stbtt_aligned_quad q;

      last_l_ = l_;
      stbtt_GetBakedQuad(m_font->getCData(),
                         m_font->getWidth(),
                         m_font->getHeight(),
                         *text__ - 32,
                         &l_,
                         &t_,
                         &q,
                         1);

      if (textAlignMode == ui::TXTALIGN_JUSTIFY) {
        if (*text__ == ' ') {
          l_ = last_l_ + math::fmax(linesInfo__[li__].white_space_w,
                                    FONT_MIN_WHITESPACE_WIDTH);
        }
      }

      // skip drawing spaces and other zero width characters
      if (q.x1 - q.x0 < cEPS_E4 || q.y1 - q.y0 < cEPS_E4) {
        ++text__;
        continue;
      }
      float h__ = (q.y1 - q.y0) * scale;
      float w__ = (q.x1 - q.x0) * scale;
      float l__ = lineX + (q.x0 - lineX) * scale;
      float t__ = lineY + (q.y0 - lineY) * scale;

      // uvs
      setUVs(math::vec2(q.s0, q.t0),
             math::vec2(q.s1, q.t0),
             math::vec2(q.s0, q.t1),
             math::vec2(q.s1, q.t1));

      float offs_ = 0.0f;
      if (textAlignMode == ui::TXTALIGN_CENTER) {
        offs_ = math::fmax((W__ - linesInfo__[li__].text_width) / 2.0f, 0.0f);
      } else if (textAlignMode == ui::TXTALIGN_RIGHT) {
        offs_ = math::fmax((W__ - linesInfo__[li__].text_width), 0.0f);
      }
      l__ += offs_;

      drawQuad(math::vec2(w__, h__),
               math::vec2(l__, t__),
               math::vec2(0, 0),
               ui::DRAWMODE_TEXT);
    } else if (*text__ == '\n') // new line
    {
      lineY += h * lh;
      lineX = v0.x;
      l_ = lineX;
      t_ = lineY;
      li__++;
    }
    ++text__;
  }

  setActiveTextureUnit(lastActiveTexUnit); // restore last active texture
};

void
ui::buildProtQuad()
{
  ASSERT(m_shader != NULL);

  // data
  math::vec3 vertices[] = {
    math::vec3(-1, -1, 0) // pos: top-left, uv: bottom-left
    ,
    math::vec3(1, -1, 1) // pos: top-right, uv: bottom-right
    ,
    math::vec3(-1, 1, 2) // pos: left-bottom, uv: top-left
    ,
    math::vec3(1, 1, 3) // pos: right-bottom, uv: top-right
  };

  rend::context_ifc* ctx = rend::context();
  m_vertexArrayObject = ctx->create_vertex_layout();
  ctx->bind_vertex_layout(m_vertexArrayObject);

  const uint32 PROT_POS_VB = m_shader->get_program_attr_index("pos");
  // ASSERT(m_shader->attrs()["transform"] != NULL);
  const uint32 TR_VB = m_shader->get_program_attr_index(
    "transform"); //*m_shader->attrs()["transform"];
  const uint32 UVS_VB =
    m_shader->get_program_attr_index("uvs"); //*m_shader->attrs()["uvs"];
  ASSERT(PROT_POS_VB != cNPOS32 && TR_VB != cNPOS32 && UVS_VB != cNPOS32)

  m_vertexBufferObjects[0] = ctx->create_buffer(
    rend::buffer_target::BUFTARGET_VERTEX,
    rend::buffer_usage::BUFUSAGE_STATIC,
    sizeof(vertices),
    &vertices[0]);
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX, m_vertexBufferObjects[0]);
  ctx->enable_vertex_attrib_array(PROT_POS_VB);
  ctx->vertex_attrib_pointer(0, 3, rend::attribute_type::ATTRTYPE_FLOAT, false, 0, 0);
  ctx->vertex_attrib_divisor(0, 0);

  m_vertexBufferObjects[1] = ctx->create_buffer(
    rend::buffer_target::BUFTARGET_VERTEX,
    rend::buffer_usage::BUFUSAGE_DYNAMIC,
    sizeof(QUAD_) * UI_MAX_QUEUE_SIZE,
    &quads_buff);
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX, m_vertexBufferObjects[1]);
  for (int mci = 0; mci < 4; mci++) {
    ctx->enable_vertex_attrib_array(TR_VB + mci);
    ctx->vertex_attrib_pointer(
      TR_VB + mci,
      4,
      rend::attribute_type::ATTRTYPE_FLOAT,
      false,
      sizeof(QUAD_),
      offsetof(QUAD_, transf) + sizeof(math::vec4) * mci);
    ctx->vertex_attrib_divisor(TR_VB + mci, 1);
  }
  ctx->enable_vertex_attrib_array(UVS_VB);
  ctx->vertex_attrib_pointer(
    UVS_VB, 4, rend::attribute_type::ATTRTYPE_FLOAT, false, sizeof(QUAD_), offsetof(QUAD_, uvs));
  ctx->vertex_attrib_divisor(UVS_VB, 1);

  uint32 indices[14] = { /* fill -> */ 0,   1, 3, 0, 3, 2,
                         /* stroke -> */ 0, 1, 1, 3, 3, 2, 2, 0 };

  m_vertexBufferObjects[2] = ctx->create_buffer(
    rend::buffer_target::BUFTARGET_INDEX,
    rend::buffer_usage::BUFUSAGE_STATIC,
    sizeof(uint32) * 14,
    indices);
  ctx->bind_buffer(rend::buffer_target::BUFTARGET_INDEX, m_vertexBufferObjects[2]);

  // glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,
  // m_vertexIndicesObjects[IND_STROKE_VB]);
  // glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(uint32) * 8, strokeIndices,
  // GL_stream_DRAW);

  // glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

  // unbind vao
  rend::context()->bind_vertex_layout(0);
};

void
ui::drawQuad()
{
  curr_elem_index++;
  curr_elem_size++;
  quad_buff_changed = true;
  if (m_force_render || curr_elem_size == MAX_QUEUE_SIZE)
    drawQueuedQuads();
}

void
ui::drawQueuedQuads()
{
  if (curr_elem_size == 0)
    return;

  // (a texture made or updated since the quads were queued has taken the
  // unit: without this their text is drawn with that one, or not at all)
  if (m_image != 0 && m_image != cNPOS32) {
    rend::context()->active_texture(m_fontTextureUnit);
    rend::context()->bind_texture_2d(m_image);
  } else if (m_font != NULL) {
    m_font->bind(m_fontTextureUnit);
  }

  if (quad_buff_changed) {
    rend::context()->bind_buffer(rend::buffer_target::BUFTARGET_VERTEX, m_vertexBufferObjects[1]);
    rend::context()->buffer_sub_data(
      rend::buffer_target::BUFTARGET_VERTEX, 0, (curr_elem_size) * sizeof(QUAD_), &quads_buff[0]);
  }

  // uint32 fillIndices[] = { 0, 1, 3, 0, 3, 2 };
  // uint32 strokeIndices[] = { 0, 1, 1, 3 , 3, 2, 2, 0 };

  // fill
  // m_shader->bindAllUniforms();
  // glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_vertexIndicesObjects[IND_FILL_VB]);
  // glBindVertexArray(m_vertexArrayObject);
  rend::context()->draw_elements_instanced(
    rend::primitive_type::PRIM_TRIANGLES,
    6,
    rend::index_type::INDEXTYPE_UINT32,
    (void*)(0 * sizeof(uint32)),
    (int32)curr_elem_size);

  // stroke
  if (m_strokeWidth > 0.0f && m_strokeColor.w > 0.0f) {
    setDrawMode(ui::DRAWMODE_LINES, true);
    // m_shader->bindAllUniforms();
    // glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,
    // m_vertexIndicesObjects[IND_STROKE_VB]);

    rend::context()->draw_elements_instanced(
      rend::primitive_type::PRIM_LINES,
      8,
      rend::index_type::INDEXTYPE_UINT32,
      (void*)(6 * sizeof(uint32)),
      (int32)curr_elem_size);
  }

  curr_elem_index = 0;
  curr_elem_size = 0;
  quad_buff_changed = false;
}
}
