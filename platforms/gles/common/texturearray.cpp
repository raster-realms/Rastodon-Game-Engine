#include "./texturearray.h"

namespace gl {

texture_array::texture_array(const char* name,
                           platf::file_ifc* file,
                           const uint32 nmaps,
                           const uint32 ncols,
                           tex_params tparams)
  : texture(name, tparams)
  , m_nmaps(nmaps)
  , m_ncols(ncols > 0 ? ncols : nmaps)
{
  ASSERT(m_nmaps > 0);
  m_texturetype = GL_TEXTURE_2D_ARRAY;
  imagedata_init_file(file);
  init();
}
texture_array::texture_array(const char* tname,
                           const uint32 twidth,
                           const uint32 theight,
                           const GLint tformat,
                           const GLint tinternalformat,
                           const GLenum ttype,
                           const uint32 nmaps,
                           const uint32 ncols,
                           tex_params tparams)
  : texture(tname, tparams)
  , m_nmaps(nmaps)
  , m_ncols(ncols > 0 ? ncols : nmaps)
{
  m_texturetype = GL_TEXTURE_2D_ARRAY;
  m_width = twidth;
  m_height = theight;
  m_format = tformat;
  m_internalformat = tinternalformat;
  m_type = ttype;
  ASSERT(m_nmaps > 0);
  imagedata_init_empty();
  init();
}

void
texture_array::init()
{
  // glTexStorage3D(GL_TEXTURE_2D_ARRAY, 0, m_internalformat, wf_, hf_,
  // m_nmaps);
  uint64 comp =
    numComponents() * typeSizeMult(); //(m_internalformat == GL_RGB) ? 3 :
                                      //((m_internalformat == GL_RGBA) ? 4 : 1);
  const uint64 nrows = math::ceil(m_nmaps / m_ncols);
  const uint64 wf_ = math::floor(m_width / (float)m_ncols);
  const uint64 hf_ = math::floor(m_height / (float)nrows);

  ASSERT(m_texture == GL_INVALID_VALUE);

  glGenTextures(1, &m_texture);
  glBindTexture(m_texturetype, m_texture);

#if ENV_PLATF == cENV_WEB
  if (m_internalformat == GL_RGBA)
    m_internalformat = GL_RGBA8;
#endif
  glTexStorage3D(GL_TEXTURE_2D_ARRAY, 5, m_internalformat, wf_, hf_, m_nmaps);
  glTexImage3D(GL_TEXTURE_2D_ARRAY,
               0,
               m_internalformat,
               wf_,
               hf_,
               m_nmaps,
               0,
               m_format,
               m_type,
               NULL);

  uint64 siz_ = wf_ * hf_;
  _size i = 0;
  ASSERT(m_imageData != NULL);
  for (int xm = 0; xm < m_ncols && i < m_nmaps; ++xm) {
    for (int ym = 0; ym < nrows && i < m_nmaps; ++ym) {
      // for (int i = 0; i < m_nmaps; ++i) {
      uint8* subimg_ = new uint8[siz_ * comp];
      // subimg_[siz_] = 0;
      const _size xStart = xm * wf_;
      const _size yStart = ym * hf_;
      for (int jk = 0; jk < hf_; ++jk) {
        platf::memcpy(&subimg_[jk * wf_ * comp],
                        &m_imageData[((yStart + jk) * m_width + xStart) * comp],
                        wf_ * comp);
      }

      // uint32 addr_ = i * (wf_ * hf_ * comp);
      glTexSubImage3D(GL_TEXTURE_2D_ARRAY,
                      0,
                      0,
                      0,
                      i,
                      wf_,
                      hf_,
                      1,
                      m_format,
                      m_type,
                      subimg_ //&m_imageData[addr_]
      );
      mSAFE_DELETE_ARR(subimg_);
      ++i;
    }
  }
  //}

  // set some parameters
  glTexParameteri(m_texturetype, GL_TEXTURE_WRAP_S, m_params.wraps);
  glTexParameteri(m_texturetype, GL_TEXTURE_WRAP_T, m_params.wrapt);

  glTexParameterf(m_texturetype, GL_TEXTURE_MIN_FILTER, m_params.minfilter);
  glTexParameterf(m_texturetype, GL_TEXTURE_MAG_FILTER, m_params.magfilter);

  post_create_texture();
}
}