#ifndef ENGINE_PLATF_DISPLAY_H_
#define ENGINE_PLATF_DISPLAY_H_

#include "../ext.h"
#include "../math.h"

#include "../structs/list.h"
#include "./displayhndl.h"

#include "../structs/string.h"

namespace platf
{

  class display
  {
  public:
    display(const uint32 width, const uint32 height, const structs::string& title);
    virtual ~display();

    const inline uint32 width() const { return m_width; }
    const inline uint32 height() const { return m_height; }

    inline void close() { m_isClosed= true; }
    inline void keepOpen() { m_isClosed= false; }

    virtual void toggleFullscreen(const bool isFullscreen) =0;

    virtual void clear(const float r, const float g, const float b, const float a)=0;
    virtual void begin_frame() =0;
    virtual void end_frame() =0;
    bool isClosed() {return m_isClosed;}
    virtual void init()=0;
    virtual void update()=0;
    // calls frame until it returns false. A platform that asks for each frame
    // itself, such as a browser, may never return from here
    virtual void run(bool (*frame)());
    virtual void setCursorPos(const int x, const int y)=0;
    virtual math::vec2 getMousePos(bool norm= true)=0;

    //keyboard bindings
    virtual int keyCodeToInputKey(int keyCode)=0;
    virtual int inputKeyToKeyCode(int inputKey)=0;

    structs::list<platf::display_hndl*> __receivers;
  protected:
    bool m_isClosed;
    uint32 m_width, m_height;
    structs::string m_title;
  };

  // The window of the platform the program is built with: that platform makes
  // it (the GL one an SDL window with a GL context).
  display* make_display(const int width, const int height, const structs::string& title);

}
#endif
