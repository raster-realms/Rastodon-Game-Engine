#include "./texture_3d.h"

#include "./texture.h"

namespace gl {

texture_3d::texture_3d()
  : m_texture(0)
  , m_layer_fbo(0)
  , m_width(0)
  , m_height(0)
  , m_depth(0)
{
  glGenTextures(1, &m_texture);
  glBindTexture(GL_TEXTURE_3D, m_texture);
  glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
  glBindTexture(GL_TEXTURE_3D, 0);
}

texture_3d::~texture_3d()
{
  if (m_layer_fbo != 0) {
    glDeleteFramebuffers(1, &m_layer_fbo);
  }
  glDeleteTextures(1, &m_texture);
}

void
texture_3d::set_image(uint32 width,
                      uint32 height,
                      uint32 depth,
                      const float* rgba)
{
  m_width = width;
  m_height = height;
  m_depth = depth;
  glBindTexture(GL_TEXTURE_3D, m_texture);
  glTexImage3D(GL_TEXTURE_3D,
               0,
               GL_RGBA32F,
               (GLsizei)width,
               (GLsizei)height,
               (GLsizei)depth,
               0,
               GL_RGBA,
               GL_FLOAT,
               rgba);
  glBindTexture(GL_TEXTURE_3D, 0);
}

void
texture_3d::set_repeating_cube(uint32 size)
{
  m_width = m_height = m_depth = size;
  glBindTexture(GL_TEXTURE_3D, m_texture);
  glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_REPEAT);
  glTexImage3D(GL_TEXTURE_3D,
               0,
               GL_RGBA8,
               (GLsizei)size,
               (GLsizei)size,
               (GLsizei)size,
               0,
               GL_RGBA,
               GL_UNSIGNED_BYTE,
               NULL);
  glBindTexture(GL_TEXTURE_3D, 0);
}

void
texture_3d::read_rgba_float(float* data, _size floatCount)
{
  if (data == NULL ||
      floatCount < (_size)m_width * (_size)m_height * (_size)m_depth * 4) {
    return;
  }
  glBindTexture(GL_TEXTURE_3D, m_texture);
  glGetTexImage(GL_TEXTURE_3D, 0, GL_RGBA, GL_FLOAT, data);
  glBindTexture(GL_TEXTURE_3D, 0);
}

void
texture_3d::bind(uint32 unit)
{
  glActiveTexture(GL_TEXTURE0 + unit);
  glBindTexture(GL_TEXTURE_3D, m_texture);
  texture::TYPE_PER_UNIT[unit] = GL_TEXTURE_3D; // for texture::unbind
}

bool
texture_3d::bind_layer_target(uint32 layer)
{
  if (m_layer_fbo == 0) {
    glGenFramebuffers(1, &m_layer_fbo);
  }
  glBindFramebuffer(GL_FRAMEBUFFER, m_layer_fbo);
  glFramebufferTextureLayer(
    GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, m_texture, 0, (GLint)layer);
  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
    return false;
  }
  glViewport(0, 0, (GLsizei)m_width, (GLsizei)m_height);
  const GLenum target = GL_COLOR_ATTACHMENT0;
  glDrawBuffers(1, &target);
  return true;
}

}
