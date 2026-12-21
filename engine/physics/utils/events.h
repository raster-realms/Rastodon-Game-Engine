// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#ifndef ENGINE_PHYSICS_UTILS_EVENTS_H_
#define ENGINE_PHYSICS_UTILS_EVENTS_H_

#include "../../math.h"
#include "../../platf.h"

namespace physics {

  class event_target;

  class event {
  public:
    event(const structs::string& atyp, event_target* atarg= NULL);
  
    structs::string type;
    event_target* target;
  };

  class event_listener {
  public:
    virtual void handle(const event* eventObj);
  };

  class event_target {
  public:

    event_target();

    event_target* addEventListener(const structs::string& type, event_listener* listener);
    event_target* removeEventListener(const structs::string& type, event_listener* listener);
    bool hasEventListener(const structs::string& type, event_listener* listener);
    bool hasAnyEventListener(const structs::string& type);

    event_target* dispatchEvent(event* event);

  protected:
    //structs::string type;
    structs::hashmap<structs::string,  structs::list<event_listener*> > listeners;
  };

}

#endif