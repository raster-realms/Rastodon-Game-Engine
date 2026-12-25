#include <platforms/gles/common/bitmap.h>

namespace gl {

  bitmap::bitmap(const char* name, uint32 width , uint32 height, uint32 numComp, const tex_params& tparams):
      gl::texture(
        name
        , width
        , height
        , (numComp == 3)? GL_RGB: ((numComp == 4)? GL_RGBA: GL_ALPHA)
        , (numComp == 3)? GL_RGB: ((numComp == 4)? GL_RGBA: GL_ALPHA)
        , GL_UNSIGNED_BYTE
        , tparams
      )
    , changed_bounds(math::vec4(0.0f, 0.0f, 0.0f, 0.0f))
    , has_changed(false)
  {
    imagedata_init_empty(); // (drawn into here, and sent again when changed)
  }

  bitmap::~bitmap() {}

  void bitmap::clear(const unsigned char* color, const uint32 numComp)
  {
    mod(0,0, m_width, m_height);
    if(color == NULL)
    {
      for(_size bytei= 0; bytei< size(); bytei++)
      {
        m_imageData[bytei]= 0;
      }
      return;
    }
    //ASSERT(numComp<= m_numComponents);
    for(_size pixic= 0; pixic< m_width*m_height; ++pixic)
    {
      for(int i= 0; i< numComp; ++i) m_imageData[pixic*numComponents()+i]= color[i];
    }
  }

  uint8 bitmap::intensityToChar(const float intensity)
  {
    return (uint8)(math::clamp(intensity, 0.0f, 1.0f)*255);
  }

  float bitmap::charToIntensity(const char color)
  {
    return color/255.0f;
  }

  void bitmap::bind(unsigned int unit)
  {
    gl::texture::bind(unit);
    if(has_changed)
    {
      uint32 comp = numComponents();
      glTexSubImage2D(GL_TEXTURE_2D, 0,
        changed_bounds.x, changed_bounds.y,
        changed_bounds.z-changed_bounds.x, changed_bounds.w-changed_bounds.y,
        (comp == 3)? GL_RGB: ((comp == 4)? GL_RGBA: GL_ALPHA),
        GL_UNSIGNED_BYTE
        , &m_imageData[(int)changed_bounds.y*m_width*comp + (int)changed_bounds.x*comp]
      );
      has_changed= false;
    }
  }

  void bitmap::mod(const _size _x, const _size _y, const _size x_, const _size y_)
  {
    if(has_changed == false) {
      changed_bounds.x= _x;
      changed_bounds.y= _y;
      changed_bounds.z= x_;
      changed_bounds.w= y_;
    }
    else
    {
      float oldx= changed_bounds.x;
      float oldy= changed_bounds.y;
      if(_x< changed_bounds.x) changed_bounds.x= _x;
      if(_y< changed_bounds.y) changed_bounds.y= _y;
      if(x_> changed_bounds.z) changed_bounds.z= x_;
      if(y_> changed_bounds.w) changed_bounds.w= y_;
    }
    changed_bounds.x= 0;
    changed_bounds.y= 0;
    changed_bounds.z= m_width;
    changed_bounds.w= m_height;
    has_changed= true;
  }

  void bitmap::set(const _size x, const _size y, const float& color)
  {
    ASSERT(numComponents() == 1);
    ASSERT(x< m_width && y< m_height);
    m_imageData[y*m_width + x]= intensityToChar(color);
    mod(x,y, x+1, y+1);
  }

  void bitmap::set(const _size x, const _size y, const math::vec3& color)
  {
    ASSERT(numComponents() == 3);
    ASSERT(x< m_width && y< m_height);

    uint8* pnt_pix= &m_imageData[y*m_width*3 + x*3];
    *(pnt_pix+0)= intensityToChar(color.x);
    *(pnt_pix+1)= intensityToChar(color.y);
    *(pnt_pix+2)= intensityToChar(color.z);
    mod(x,y, x+1, y+1);
  }

  void bitmap::set(const _size x, const _size y, const math::vec4& color)
  {
    ASSERT(numComponents() == 4);

    ASSERT(x< m_width && y< m_height);

    uint8* pnt_pix= &m_imageData[y*m_width*4 + x*4];
    *(pnt_pix+0)= intensityToChar(color.x);
    *(pnt_pix+1)= intensityToChar(color.y);
    *(pnt_pix+2)= intensityToChar(color.z);
    *(pnt_pix+3)= intensityToChar(color.w);
    mod(x,y, x+1, y+1);
    /*glTexSubImage2D(GL_TEXTURE_2D, 0,
        changed_bounds.x, changed_bounds.y,
        changed_bounds.z-changed_bounds.x, changed_bounds.w-changed_bounds.y,
        (m_numComponents== 3)? GL_RGB: ((m_numComponents== 4)? GL_RGBA: GL_ALPHA),
        GL_UNSIGNED_BYTE
        , &m_imageData[(int)changed_bounds.y*m_width*m_numComponents + (int)changed_bounds.x*m_numComponents]
    );*/
  }

}