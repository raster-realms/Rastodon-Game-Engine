#include <platforms/gles/common/framebuffer.h>

#include "engine/physics/clock.h"

namespace gl {

static void
apply_framebuffer_draw_buffers(const uint32 colorBuffNum, GLuint* colorBuffs)
{
  if (colorBuffNum > 0) {
    glDrawBuffers((GLsizei)colorBuffNum, colorBuffs);
  } else {
    GLenum none = GL_NONE;
    glDrawBuffers(1, &none);
  }
}

static GLuint ss_vertexArrayObject = cNPOS32;
static GLuint ss_vertexBufferObjects[2] = { 0, 0 };

#define TEMP_INST_TEST 1

void
framebuffer::create_render_quad()
{
  if (ss_vertexArrayObject != cNPOS32)
    return;

  // data
  math::vec2 vertices[] = {
    math::vec2(-1.0f, -1.0f) // pos: top-left
    ,
    math::vec2(1.0f, -1.0f) // pos: top-right
    ,
    math::vec2(-1.0f, 1.0f) // pos: left-bottom
    ,
    math::vec2(1.0f, 1.0f) // pos: right-bottom
  };

  // generate vertex array object
  glGenVertexArrays(1, &ss_vertexArrayObject);

  // bind vao
  glBindVertexArray(ss_vertexArrayObject);

  // generate a buffer and take a ref
  glGenBuffers(2, ss_vertexBufferObjects);

  // bind quad vertices
  glBindBuffer(GL_ARRAY_BUFFER, ss_vertexBufferObjects[0]);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), &vertices[0], GL_STATIC_DRAW);

  glEnableVertexAttribArray(0); // vertices get bound to first attribute
  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, 0);
#ifdef TEMP_INST_TEST
  glVertexAttribDivisor(0, 0); // same for all instances
#endif

  // Add instanced attributes here.

  uint32 indices[6] = { 0, 1, 3, 0, 3, 2 };

  // glGenBuffers(1, &IndexVBOID);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ss_vertexBufferObjects[1]);
  glBufferData(
    GL_ELEMENT_ARRAY_BUFFER, sizeof(uint32) * 6, indices, GL_STATIC_DRAW);

  // unbind vao
  glBindVertexArray(0);
}

void
framebuffer::render_quad(
  gl::shader* screenshader,
  const structs::hashmap<structs::string, gl::texture*>& textures,
  const math::vec4& screenbounds,
  structs::hashmap<structs::string, structs::triple<float*, int, int>>*
    screen_space_uniforms,
  RENDER_QUAD_BIND_FN afterUseBind,
  void* afterUseUserdata)
{
  ASSERT(ss_vertexArrayObject != cNPOS32);
  ASSERT(screenshader != NULL);

  glBindVertexArray(ss_vertexArrayObject);

  // bind shader
  screenshader->set_active_program(gl::shader_program::PROGRAM_RENDERPASS);
  screenshader->active_program()->use();
  // uint8 texindex= 0;

  // bind textures
  for (int texi = 0; texi < textures.size(); texi++) {
    auto keyval__ = textures.keyval(texi);
    _size ind_ = screenshader->get_uniform_locat(keyval__.first.cstr());
    screenshader->texsampler(ind_, texi);

    glActiveTexture(GL_TEXTURE0 + texi);
    glBindTexture(GL_TEXTURE_2D, keyval__.second->id());
  }
  gl::shader::uniform1f(screenshader->active_program()->get_uniform_locat("t"),
                        physics::clock::global.t);
  gl::shader::uniform1f(screenshader->active_program()->get_uniform_locat("dt"),
                        physics::clock::global.dt);

  if (screen_space_uniforms != NULL) {
    screenshader->active_program()->bind_uniforms_floatN(
      *screen_space_uniforms);
  }

  if (afterUseBind != NULL) {
    afterUseBind(screenshader, afterUseUserdata);
  }

  glViewport(screenbounds.x, screenbounds.y, screenbounds.z, screenbounds.w);

  // draw quad
  glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

  for (int btexi = 0; btexi < textures.size(); btexi++) {
    glActiveTexture(GL_TEXTURE0 + btexi);
    glBindTexture(GL_TEXTURE_2D, 0);
  }

  glBindVertexArray(0);
}

void
framebuffer::render_quad_multi(
  gl::shader* screenshader,
  const structs::hashmap<structs::string, gl::texture*>& textures,
  const math::vec4& screenbounds,
  structs::hashmap<structs::string, structs::triple<float*, int, int>>*
    screen_space_uniforms,
  int numberOfInstances)
{

  ASSERT(ss_vertexArrayObject != cNPOS32);
  ASSERT(screenshader != NULL);

  glBindVertexArray(ss_vertexArrayObject);

  // bind shader
  screenshader->set_active_program(gl::shader_program::PROGRAM_RENDERPASS);
  screenshader->active_program()->use();
  // uint8 texindex= 0;

  // bind textures
  for (int texi = 0; texi < textures.size(); texi++) {
    auto keyval__ = textures.keyval(texi);
    _size ind_ = screenshader->get_uniform_locat(keyval__.first.cstr());
    screenshader->texsampler(ind_, texi);

    glActiveTexture(GL_TEXTURE0 + texi);
    glBindTexture(GL_TEXTURE_2D, keyval__.second->id());
  }
  gl::shader::uniform1f(screenshader->active_program()->get_uniform_locat("t"),
                        physics::clock::global.t);
  gl::shader::uniform1f(screenshader->active_program()->get_uniform_locat("dt"),
                        physics::clock::global.dt);

  if (screen_space_uniforms != NULL) {
    screenshader->active_program()->bind_uniforms_floatN(
      *screen_space_uniforms);
  }

  glViewport(screenbounds.x, screenbounds.y, screenbounds.z, screenbounds.w);

  // draw quad
  glDrawElementsInstanced(GL_TRIANGLES,
                          6,
                          GL_UNSIGNED_INT,
                          0,
                          numberOfInstances > 1 ? numberOfInstances : 1);

  for (int btexi = 0; btexi < textures.size(); btexi++) {
    glActiveTexture(GL_TEXTURE0 + btexi);
    glBindTexture(GL_TEXTURE_2D, 0);
  }

  glBindVertexArray(0);
}

void
framebuffer::draw_screen_quad()
{
  ASSERT(ss_vertexArrayObject != cNPOS32);
  glBindVertexArray(ss_vertexArrayObject);
  glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
  glBindVertexArray(0);
}

void
framebuffer::delete_screen_quad()
{
  if (ss_vertexArrayObject == cNPOS32)
    return;
  glDeleteBuffers(2, &ss_vertexBufferObjects[0]);
  glDeleteVertexArrays(1, &ss_vertexArrayObject);
}

framebuffer::framebuffer(const uint32 framewidth,
                         const uint32 frameheight,
                         const structs::list<gl::texture*>& colormaps,
                         gl::texture* depthmap)
  : m_display(NULL)
  , m_width(framewidth)
  , m_height(frameheight)
  , m_texnum(0)
  , m_colorbuffnum(0)
  , m_texturepnts(NULL)
  , m_colorbuffs(NULL)
  , m_depth_texture(NULL)
{
  init(colormaps, depthmap);
}

framebuffer::framebuffer(platf::display* display,
                         const structs::list<gl::texture*>& colormaps,
                         gl::texture* depthmap)
  : m_display(display)
  , m_width(display->width())
  , m_height(display->height())
  , m_texnum(0)
  , m_colorbuffnum(0)
  , m_texturepnts(NULL)
  , m_colorbuffs(NULL)
  , m_depth_texture(NULL)
{
  init(colormaps, depthmap);
}

framebuffer::~framebuffer()
{
  mSAFE_DELETE_ARR(m_texturepnts);
  mSAFE_DELETE_ARR(m_colorbuffs);
  glDeleteFramebuffers(1, &m_frameBufferObject);
  // glDeleteTextures(FB_TEX_SIZE, m_textures);
}

void
framebuffer::bind()
{
  // glBindTexture(GL_TEXTURE_2D, 0);
  /*
    It is also possible to bind a framebuffer to a read or write
    target specifically by binding to GL_READ_FRAMEBUFFER
    or GL_DRAW_FRAMEBUFFER respectively.
  */
  glBindFramebuffer(GL_FRAMEBUFFER, m_frameBufferObject);

  apply_framebuffer_draw_buffers(m_colorbuffnum, m_colorbuffs);

  // if(m_display != NULL) { glViewport(0,0, m_display->width(),
  // m_display->height()); }
  glViewport(0, 0, m_width, m_height);

  // glClearColor(0.0, 0.0, 0.0, 1.0);
  if (m_colorbuffnum > 0) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  } else if (m_depth_texture != NULL) {
    glClear(GL_DEPTH_BUFFER_BIT);
  }
  // DO NOT DELETE: THIS IS ESSENTIAL FOR THE
  // framebuffer TO WORK !!!
}

void
framebuffer::bind_preserve()
{
  glBindFramebuffer(GL_FRAMEBUFFER, m_frameBufferObject);
  apply_framebuffer_draw_buffers(m_colorbuffnum, m_colorbuffs);
  glViewport(0, 0, m_width, m_height);
}

void
framebuffer::bind_id_pass()
{
  glBindFramebuffer(GL_FRAMEBUFFER, m_frameBufferObject);
  apply_framebuffer_draw_buffers(m_colorbuffnum, m_colorbuffs);
  glViewport(0, 0, m_width, m_height);
  glEnable(GL_DEPTH_TEST);
  glDepthFunc(GL_LESS);
  glDepthMask(GL_TRUE);
  glDisable(GL_BLEND);
  glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void
framebuffer::read_region_rgba(const int x,
                              const int y,
                              const int w,
                              const int h,
                              GLubyte* colorOut) const
{
  GLint prevReadFbo = 0;
  GLint prevReadBuf = GL_COLOR_ATTACHMENT0;
  glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &prevReadFbo);
  glGetIntegerv(GL_READ_BUFFER, &prevReadBuf);

  glBindFramebuffer(GL_READ_FRAMEBUFFER, m_frameBufferObject);
  glReadBuffer(GL_COLOR_ATTACHMENT0);
  glReadPixels(x, y, w, h, GL_RGBA, GL_UNSIGNED_BYTE, colorOut);

  glBindFramebuffer(GL_READ_FRAMEBUFFER, prevReadFbo);
  glReadBuffer((GLenum)prevReadBuf);
}

void
framebuffer::read_region_rgba_depth(const int x,
                                    const int y,
                                    const int w,
                                    const int h,
                                    GLubyte* colorOut,
                                    GLuint* depthOut) const
{
  GLint prevReadFbo = 0;
  GLint prevReadBuf = GL_COLOR_ATTACHMENT0;
  glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &prevReadFbo);
  glGetIntegerv(GL_READ_BUFFER, &prevReadBuf);

  glBindFramebuffer(GL_READ_FRAMEBUFFER, m_frameBufferObject);
  glReadBuffer(GL_COLOR_ATTACHMENT0);
  glReadPixels(x, y, w, h, GL_RGBA, GL_UNSIGNED_BYTE, colorOut);
  glReadPixels(
    x, y, w, h, GL_DEPTH_COMPONENT, GL_UNSIGNED_SHORT, depthOut);

  glBindFramebuffer(GL_READ_FRAMEBUFFER, prevReadFbo);
  glReadBuffer((GLenum)prevReadBuf);
}

void
framebuffer::read_region_attachment_rgba_float(const int attachmentIndex,
                                               const int x,
                                               const int y,
                                               const int w,
                                               const int h,
                                               float* rgbaOut) const
{
  if (attachmentIndex < 0 || (uint32)attachmentIndex >= m_colorbuffnum) {
    return;
  }

  GLint prevReadFbo = 0;
  GLint prevReadBuf = GL_COLOR_ATTACHMENT0;
  glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &prevReadFbo);
  glGetIntegerv(GL_READ_BUFFER, &prevReadBuf);

  glBindFramebuffer(GL_READ_FRAMEBUFFER, m_frameBufferObject);
  glReadBuffer(GL_COLOR_ATTACHMENT0 + attachmentIndex);
  glReadPixels(x, y, w, h, GL_RGBA, GL_FLOAT, rgbaOut);

  glBindFramebuffer(GL_READ_FRAMEBUFFER, prevReadFbo);
  glReadBuffer((GLenum)prevReadBuf);
}

void
framebuffer::set_colormap_texture(gl::texture* newColorMapTex,
                                  _size colorMapIndex,
                                  bool clear)
{
  if (newColorMapTex != NULL && m_texnum > colorMapIndex) {

    m_texturepnts[colorMapIndex] = newColorMapTex->id();
    glFramebufferTexture2D(GL_FRAMEBUFFER,
                           GL_COLOR_ATTACHMENT0 + colorMapIndex,
                           GL_TEXTURE_2D,
                           m_texturepnts[colorMapIndex],
                           0);
    glBindTexture(GL_TEXTURE_2D, m_texturepnts[colorMapIndex]);
    // glClearColor(0.0, 0.0, 0.0, 0.0);
    if (clear) {
      glClear(GL_COLOR_BUFFER_BIT);
    }
  }
}

void
framebuffer::set_depthmap_texture(gl::texture* newDepthMapTex, bool clear)
{
  if (newDepthMapTex != NULL && m_texnum > m_colorbuffnum) {

    m_texturepnts[m_colorbuffnum] = newDepthMapTex->id();
    m_depth_texture = newDepthMapTex;
    m_width = newDepthMapTex->width();
    m_height = newDepthMapTex->height();
    glFramebufferTexture2D(GL_FRAMEBUFFER,
                           GL_DEPTH_ATTACHMENT,
                           GL_TEXTURE_2D,
                           m_texturepnts[m_colorbuffnum],
                           0);
    apply_framebuffer_draw_buffers(m_colorbuffnum, m_colorbuffs);
    if (clear) {
      glClear(GL_DEPTH_BUFFER_BIT);
    }
  }
}

void
framebuffer::rebind()
{
  glBindFramebuffer(GL_FRAMEBUFFER, 0);

  glBindFramebuffer(GL_FRAMEBUFFER, m_frameBufferObject);

  ASSERT(m_width > 0 && m_height > 0);

  if (m_colorbuffnum > 0) {
    m_colorbuffs = new GLuint[m_colorbuffnum];
    for (int bi = 0; bi < m_colorbuffnum; bi++) {

      glFramebufferTexture2D(GL_FRAMEBUFFER,
                             GL_COLOR_ATTACHMENT0 + bi,
                             GL_TEXTURE_2D,
                             m_texturepnts[bi],
                             0);
    }
  }

  glFramebufferTexture2D(GL_FRAMEBUFFER,
                         GL_DEPTH_ATTACHMENT,
                         GL_TEXTURE_2D,
                         m_texturepnts[m_colorbuffnum],
                         0);
  apply_framebuffer_draw_buffers(m_colorbuffnum, m_colorbuffs);
}

int32
framebuffer::current_binding()
{
  GLint fbo = 0;
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &fbo);
  return (int32)fbo;
}

void
framebuffer::bind_binding(int32 fbo)
{
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)fbo);
}

void
framebuffer::unbind()
{
  // normally the framebuffer should have completed rendering at this point
  ASSERT(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);

  // return rendering control to the main frame buffer, ie. screen buffer;
  glBindFramebuffer(GL_FRAMEBUFFER, 0);

  GLenum defaultDrawBuffer = GL_BACK;
  glDrawBuffers(1, &defaultDrawBuffer);

  if (m_display != NULL) {
    glViewport(0, 0, m_display->width(), m_display->height());
  }
}

void
framebuffer::init(const structs::list<gl::texture*>& colormaps,
                  gl::texture* depthmap)
{
  glGenFramebuffers(1, &m_frameBufferObject);

  // bind framebuffer for attribute attachments
  glBindFramebuffer(GL_FRAMEBUFFER, m_frameBufferObject);

  ASSERT(m_width > 0 && m_height > 0);

  // check for null tex maps
#ifdef ENV_MODE_DEBUG
  for (int chti = 0; chti < colormaps.size(); chti++) {
    ASSERT(colormaps[chti] != NULL);
  }
#endif

  // generate textures
  m_colorbuffnum = colormaps.size();

  m_texnum = m_colorbuffnum + ((depthmap != NULL) ? 1 : 0); // mLEN(buffs);
  m_texturepnts = new GLuint[m_texnum];
  m_colormap_textures = colormaps;
  m_depth_texture = depthmap;

  if (m_colorbuffnum > 0) {
    m_colorbuffs = new GLuint[m_colorbuffnum];
    for (int bi = 0; bi < m_colorbuffnum; bi++) {
      m_texturepnts[bi] = colormaps[bi]->id();

      glFramebufferTexture2D(GL_FRAMEBUFFER,
                             GL_COLOR_ATTACHMENT0 + bi,
                             GL_TEXTURE_2D,
                             m_texturepnts[bi],
                             0);

      m_colorbuffs[bi] = GL_COLOR_ATTACHMENT0 + bi;
    }
  }

  if (depthmap != NULL) {
    m_texturepnts[m_colorbuffnum] = depthmap->id();
    glFramebufferTexture2D(GL_FRAMEBUFFER,
                           GL_DEPTH_ATTACHMENT,
                           GL_TEXTURE_2D,
                           m_texturepnts[m_colorbuffnum],
                           0);
  }

  apply_framebuffer_draw_buffers(m_colorbuffnum, m_colorbuffs);

  glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

rend::texture_ifc*
framebuffer::color_attachment(uint32 index)
{
  if (index >= (uint32)m_colormap_textures.size()) {
    return NULL;
  }
  return m_colormap_textures[index];
}

rend::texture_ifc*
framebuffer::depth_attachment()
{
  return m_depth_texture;
}

}

#undef TEMP_INST_TEST