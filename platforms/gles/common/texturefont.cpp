#include "./texturefont.h"

#include <GL/glew.h>

namespace gl {

  texture_font::texture_font(
    const structs::string& name
    , platf::file_ifc* file
    , const int texWidth
    , const int texHeight
  ):
    texture(name.cstr(),tex_params(GL_CLAMP_TO_EDGE, GL_CLAMP_TO_EDGE, GL_LINEAR, GL_LINEAR))
  {
    m_cdata= new stbtt_bakedchar[96];// ASCII 32..126 is 95 glyphs

    res::stream* fontStream= new res::stream(file);
    ASSERT(fontStream->size()>0);
    uint8* ttfBuffer= new uint8[fontStream->size()];
      
    fontStream->read_raw(ttfBuffer, fontStream->size());

    m_bakedHeight= 32;
    m_width= texWidth;
    m_height= texHeight;

    m_imageData = new uint8[texWidth * texHeight];
    stbtt_BakeFontBitmap(ttfBuffer, 0, m_bakedHeight, m_imageData, texWidth, texHeight, 32, 96, m_cdata);

    ASSERT(m_imageData != NULL);
    //f_initTexture(m_bitmap);
    init();
    delete fontStream;
    delete[] ttfBuffer;
  };

  texture_font::~texture_font(){
    if(m_cdata!= NULL) delete[] m_cdata;
  }
  
  void texture_font::init()
  {
    create_texture();

  #if ENV_PLATF==cENV_WEB
    glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE, m_width, m_height, 0, GL_LUMINANCE, GL_UNSIGNED_BYTE, m_imageData);
  #else
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, m_width, m_height, 0, GL_RED, GL_UNSIGNED_BYTE, m_imageData);
  #endif
    ASSERT(m_texture != GL_INVALID_VALUE);

    post_create_texture();
  }

  bool texture_font::reload_from_file(platf::file_ifc* file)
  {
    if (file == NULL || m_texture == GL_INVALID_VALUE) {
      return false;
    }

    res::stream* fontStream = new res::stream(file);
    if (fontStream->size() == 0) {
      mSAFE_DELETE(fontStream);
      return false;
    }

    uint8* ttfBuffer = new uint8[fontStream->size()];
    fontStream->read_raw(ttfBuffer, fontStream->size());
    mSAFE_DELETE(fontStream);

    if (m_cdata == NULL) {
      m_cdata = new stbtt_bakedchar[96];
    }

    const int texWidth = m_width > 0 ? m_width : 512;
    const int texHeight = m_height > 0 ? m_height : 512;
    m_width = texWidth;
    m_height = texHeight;

    mSAFE_DELETE_ARR(m_imageData);
    m_imageData = new uint8[texWidth * texHeight];
    stbtt_BakeFontBitmap(
      ttfBuffer, 0, m_bakedHeight, m_imageData, texWidth, texHeight, 32, 96, m_cdata);
    mSAFE_DELETE_ARR(ttfBuffer);

    glBindTexture(m_texturetype, m_texture);
#if ENV_PLATF == cENV_WEB
    glTexImage2D(GL_TEXTURE_2D,
                 0,
                 GL_LUMINANCE,
                 m_width,
                 m_height,
                 0,
                 GL_LUMINANCE,
                 GL_UNSIGNED_BYTE,
                 m_imageData);
#else
    glTexImage2D(GL_TEXTURE_2D,
                 0,
                 GL_RED,
                 m_width,
                 m_height,
                 0,
                 GL_RED,
                 GL_UNSIGNED_BYTE,
                 m_imageData);
#endif
    post_create_texture();
    return true;
  }

}