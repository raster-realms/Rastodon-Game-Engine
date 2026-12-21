#ifndef ENGINE_GL_TEXTUREFONT_H_
#define ENGINE_GL_TEXTUREFONT_H_

#include "engine/3rdparty/stb/stb_truetype.h"
#include "engine/structs.h"
#include "./texture.h"

namespace gl {

  class texture_font: public texture
  {
  public:
    texture_font(
      const structs::string& name
      , platf::file_ifc* file
      , const int texWidth= 512
      , const int texHeight= 512
    );
    ~texture_font();
    inline stbtt_bakedchar* getCData() const { return m_cdata; }
    inline const float getBakedHeight() const { return m_bakedHeight; }
    inline const uint8* atlas_pixels() const { return m_imageData; }

    bool reload_from_file(platf::file_ifc* file);
  protected:
    //virtual void f_initTexture(const unsigned char* imageBuffer);
    virtual void init();
  private:
    stbtt_bakedchar* m_cdata;
    float m_bakedHeight;
    //unsigned char* m_bitmap;
  };

}

#endif