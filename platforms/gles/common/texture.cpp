#include "engine/3rdparty/stb/stb_image.h"

#include "./texture.h"

#include "engine/data/memstore/memstore_resource.h"

namespace gl {

_size texture::last_bound_tex = 0;

int32 texture::MAX_TEXTURE_UNITS = 0; // GL_MAX_TEXTURE_IMAGE_UNITS;
GLenum texture::TYPE_PER_UNIT[MAX_LIMIT_TEX_UNITS] = {};

void
texture::init_texture_params()
{
  glGetIntegerv(GL_MAX_TEXTURE_IMAGE_UNITS, &gl::texture::MAX_TEXTURE_UNITS);
  if (gl::texture::MAX_TEXTURE_UNITS <= 0) {
    gl::texture::MAX_TEXTURE_UNITS = 32;
  }
  for (int tui = 0; tui < MAX_LIMIT_TEX_UNITS; ++tui) {
    texture::TYPE_PER_UNIT[tui] = 0;
  }
}

uint8
texture::size_from_type(const GLenum gltype)
{
  switch (gltype) {
    case GL_UNSIGNED_BYTE:
      return sizeof(GLbyte);
    case GL_SHORT:
      return sizeof(GLshort);
    case GL_UNSIGNED_SHORT:
      return sizeof(GLushort);
    case GL_UNSIGNED_INT:
      return sizeof(GLint);
    case GL_FLOAT:
      return sizeof(GLfloat);
    case GL_HALF_FLOAT:
      return 2;
    default:
      ASSERT(false);
      return 0;
  }
}

texture::texture(const char* name, tex_params tparams)
  : name(name)
  , m_imageData(NULL)
  , m_width(0)
  , m_height(0)
  , m_format(-1)
  , m_internalformat(-1)
  , m_type(GL_NONE)
  , m_texture(GL_INVALID_VALUE)
  , m_params(tparams)
  , m_texturetype(GL_TEXTURE_2D)
{}
texture::texture(const char* name, platf::file_ifc* file, tex_params tparams)
  : name(structs::string(name))
  , m_imageData(NULL)
  , m_width(0)
  , m_height(0)
  , m_format(-1)
  , m_internalformat(-1)
  , m_type(GL_NONE)
  , m_texture(GL_INVALID_VALUE)
  , m_params(tparams)
  , m_texturetype(GL_TEXTURE_2D)
{
  imagedata_init_file(file);
  init();
  imagedata_reset(); // (it is on the card now)
}

texture::texture(const char* tname,
                 const uint32 twidth,
                 const uint32 theight,
                 const GLint tformat,
                 const GLint tinternalformat,
                 const GLenum ttype,
                 tex_params tparams,
                 uint8* texdata,
                 _size texlen)
  : name(tname)
  , m_imageData(NULL)
  , m_width(twidth)
  , m_height(theight)
  , m_format(tformat)
  , m_internalformat(tinternalformat)
  , m_type(ttype)
  , m_texture(GL_INVALID_VALUE)
  , m_params(tparams)
  , m_texturetype(GL_TEXTURE_2D)
{
  if (texdata != NULL && texlen > 0) {
    imagedata_init_str(texdata, texlen);
  } else {
    imagedata_init_empty();
  }
  init();
  imagedata_reset();
}

texture::~texture()
{
  mSAFE_DELETE_ARR(m_imageData);
  if (m_texture != GL_INVALID_VALUE && m_texture != 0) {
    glDeleteTextures(1, &m_texture);
  }
  m_texture = GL_INVALID_VALUE;
}

void
texture::set_usage_memstore_asset(data::memstore_resource* asset)
{
  m_usageMemstoreAsset = asset;
}

void
texture::bind(unsigned int unit)
{
  ASSERT(unit < texture::MAX_TEXTURE_UNITS);

  if (m_usageMemstoreAsset != NULL) {
    m_usageMemstoreAsset->report_usage();
  }

  glActiveTexture(GL_TEXTURE0 + unit);
  glBindTexture(m_texturetype, m_texture);
  TYPE_PER_UNIT[unit] = m_texturetype;
  texture::last_bound_tex = m_texture;
}

void
texture::unbind(const unsigned int unit)
{
  // ASSERT(unit< texture::MAX_TEXTURE_UNITS);

  // glDisable(GL_BLEND);
  if (TYPE_PER_UNIT[unit] == 0)
    return;
  glActiveTexture(GL_TEXTURE0 + unit);
  glBindTexture(TYPE_PER_UNIT[unit], 0);
  TYPE_PER_UNIT[unit] = 0;
}

void
texture::init()
{
  create_texture();

  glTexImage2D(GL_TEXTURE_2D,
               0,
               m_internalformat,
               m_width,
               m_height,
               0,
               m_format,
               m_type,
               m_imageData);

  post_create_texture();
}

void
texture::imagedata_reset()
{
  if (m_imageData != NULL) {
    mSAFE_DELETE_ARR(m_imageData);
    m_imageData = NULL;
  }
}

void
texture::imagedata_init_empty()
{
  imagedata_reset();

  uint8 comp = numComponents();
  uint8 size_mlt = typeSizeMult();

  int sizearr_ = (m_width * m_height * comp) * size_mlt;
  ASSERT(sizearr_ > 0);
  if (sizearr_ == 0) {
    return;
  }
  m_imageData = new uint8[sizearr_];

  for (_size ei = 0; ei < sizearr_; ei++) {
    m_imageData[ei] = 0;
  }
}

void
texture::imagedata_init_str(uint8* str, _size strsiz)
{
  imagedata_reset();

  int wdth = m_width;
  int hgth = m_height;
  int comp = 0;

  m_imageData = stbi_load_from_memory(str, strsiz, &wdth, &hgth, &comp, 0);

  // flip for open gl to use top-left coords, instead of bottom-left
  // flip_tex_y();

  m_width = wdth;
  m_height = hgth;

  // determine type and format
  /*
  #if ENV_PLATF == cENV_WEB
    m_format = m_internalformat = (comp == 3) ? GL_RGB8 : ((comp == 4) ?
  GL_RGBA8 : GL_ALPHA8); #endif
 */
  m_format = m_internalformat =
    (comp == 3) ? GL_RGB : ((comp == 4) ? GL_RGBA : GL_ALPHA);
  m_type = GL_UNSIGNED_BYTE;

  ASSERT(m_imageData != NULL);
}

void
texture::imagedata_init_file(platf::file_ifc* file)
{
  imagedata_reset();

  // retreive image buffer throught a file stream
  res::stream* imageStream = new res::stream(file);
  ASSERT(imageStream->size() > 0);
  uint8* fileBuffer = new uint8[imageStream->size()];
  imageStream->read_raw(fileBuffer, imageStream->size());

  imagedata_init_str(fileBuffer, imageStream->size());

  ASSERT(m_imageData != NULL);

  mSAFE_DELETE(imageStream);
  mSAFE_DELETE_ARR(fileBuffer);
}

void
texture::create_texture()
{
  ASSERT(m_texture == GL_INVALID_VALUE);
  glGenTextures(1, &m_texture);
  glBindTexture(m_texturetype, m_texture);
}

bool
texture::reload_from_file(platf::file_ifc* file)
{
  if (file == NULL || m_texture == GL_INVALID_VALUE ||
      m_texturetype != GL_TEXTURE_2D) {
    return false;
  }

  res::stream* imageStream = new res::stream(file);
  if (imageStream->size() == 0) {
    mSAFE_DELETE(imageStream);
    return false;
  }

  uint8* fileBuffer = new uint8[imageStream->size()];
  imageStream->read_raw(fileBuffer, imageStream->size());
  imagedata_init_str(fileBuffer, imageStream->size());
  mSAFE_DELETE(imageStream);
  mSAFE_DELETE_ARR(fileBuffer);

  if (m_imageData == NULL) {
    return false;
  }

  glBindTexture(m_texturetype, m_texture);
  glTexImage2D(GL_TEXTURE_2D,
               0,
               m_internalformat,
               m_width,
               m_height,
               0,
               m_format,
               m_type,
               m_imageData);
  post_create_texture();
  glBindTexture(m_texturetype, 0);
  imagedata_reset();
  return true;
}

void
texture::post_create_texture()
{
  // set some parameters
  glTexParameteri(m_texturetype, GL_TEXTURE_WRAP_S, m_params.wraps);
  glTexParameteri(m_texturetype, GL_TEXTURE_WRAP_T, m_params.wrapt);

  glTexParameterf(m_texturetype, GL_TEXTURE_MIN_FILTER, m_params.minfilter);
  glTexParameterf(m_texturetype, GL_TEXTURE_MAG_FILTER, m_params.magfilter);

  if (m_params.minfilter == GL_NEAREST_MIPMAP_NEAREST ||
      m_params.minfilter == GL_NEAREST_MIPMAP_LINEAR ||
      m_params.minfilter == GL_LINEAR_MIPMAP_NEAREST ||
      m_params.minfilter == GL_LINEAR_MIPMAP_LINEAR) {
    // glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_TRUE);
    // glTexParameterf(m_texturetype, GL_TEXTURE_LOD_BIAS, 3);
    glGenerateMipmap(m_texturetype);
  }

  glBindTexture(m_texturetype, 0);
}

void
texture::apply_params(const tex_params& tparams)
{
  m_params = tparams;
  if (m_texture == 0 || m_texture == GL_INVALID_VALUE) {
    return;
  }
  glBindTexture(m_texturetype, m_texture);
  post_create_texture();
}

void
texture::configure_shadow_depth_sampler()
{
  if (m_texture == GL_INVALID_VALUE || m_texturetype != GL_TEXTURE_2D) {
    return;
  }
  if (m_format != GL_DEPTH_COMPONENT &&
      m_internalformat != GL_DEPTH_COMPONENT &&
      m_internalformat != GL_DEPTH_COMPONENT16 &&
      m_internalformat != GL_DEPTH_COMPONENT24 &&
      m_internalformat != GL_DEPTH_COMPONENT32 &&
      m_internalformat != GL_DEPTH_COMPONENT32F) {
    return;
  }

  glBindTexture(m_texturetype, m_texture);
  glTexParameteri(m_texturetype, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(m_texturetype, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(m_texturetype, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
  glTexParameteri(m_texturetype, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
  const float borderColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
  glTexParameterfv(m_texturetype, GL_TEXTURE_BORDER_COLOR, borderColor);
  glTexParameteri(m_texturetype, GL_TEXTURE_COMPARE_MODE, GL_NONE);
  glBindTexture(m_texturetype, 0);
}

void
texture::flip_tex_y()
{
  ASSERT(m_width != 0 && m_height != 0);

  _size comp = numComponents();
  uint8 size_mlt = typeSizeMult();
  _size siz_ = m_width * m_height * comp * size_mlt;
  uint8* imgrow_ = new uint8[siz_];
  // subimg_[siz_] = 0;
  for (int jk = 0; jk < m_height; ++jk) {
    platf::memcpy(
      &imgrow_[jk * m_width * comp * size_mlt],
      &m_imageData[((m_height - jk - 1) * m_width) * comp * size_mlt],
      m_width * comp * size_mlt);
  }
  mSAFE_DELETE_ARR(imgrow_);
}

void
texture::read_pixels_rgba_float(float* data, _size floatCount)
{
  if (data == NULL || floatCount == 0) {
    return;
  }
  glBindTexture(m_texturetype, m_texture);
  glGetTexImage(m_texturetype, 0, GL_RGBA, GL_FLOAT, (void*)data);
  glBindTexture(m_texturetype, 0);
}

void
texture::read_depth_float(float* data, _size floatCount)
{
  if (data == NULL || floatCount == 0) {
    return;
  }
  glBindTexture(m_texturetype, m_texture);
  glGetTexImage(m_texturetype, 0, GL_DEPTH_COMPONENT, GL_FLOAT, (void*)data);
  glBindTexture(m_texturetype, 0);
}

void
texture::upload_sub_image(uint32 x,
                          uint32 y,
                          uint32 width,
                          uint32 height,
                          const void* pixels)
{
  if (m_texture == GL_INVALID_VALUE || pixels == NULL || width == 0 ||
      height == 0) {
    return;
  }

  // the rows follow each other, whatever their length
  GLint alignment = 4;
  glGetIntegerv(GL_UNPACK_ALIGNMENT, &alignment);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glBindTexture(m_texturetype, m_texture);
  glTexSubImage2D(m_texturetype,
                  0,
                  (GLint)x,
                  (GLint)y,
                  (GLsizei)width,
                  (GLsizei)height,
                  m_format,
                  m_type,
                  pixels);
  if (m_params.minfilter != GL_NEAREST && m_params.minfilter != GL_LINEAR) {
    glGenerateMipmap(m_texturetype);
  }
  glBindTexture(m_texturetype, 0);
  glPixelStorei(GL_UNPACK_ALIGNMENT, alignment);
}

rend::texture_format
texture::format() const
{
  switch (m_internalformat) {
    case GL_RGB:
    case GL_RGB16F:
      return rend::texture_format::TEXFMT_RGB8;
    case GL_DEPTH_COMPONENT:
    case GL_DEPTH_COMPONENT16:
      return rend::texture_format::TEXFMT_DEPTH16;
    case GL_RGBA:
    case GL_RGBA16F:
    default:
      return rend::texture_format::TEXFMT_RGBA8;
  }
}

gl::texture*
create_depthmap(const structs::string& name,
                const uint32 twidth,
                const uint32 theight)
{
#if ENV_PLATF == cENV_WEB
  return new gl::texture(name.cstr(),
                         twidth,
                         theight,
                         GL_DEPTH_COMPONENT16,
                         GL_DEPTH_COMPONENT,
                         GL_UNSIGNED_SHORT);
#else
  return new gl::texture(name.cstr(),
                         twidth,
                         theight,
                         GL_DEPTH_COMPONENT,
                         GL_DEPTH_COMPONENT,
                         GL_UNSIGNED_SHORT);
#endif
}

}
