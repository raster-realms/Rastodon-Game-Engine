// Ported from cannon.js (MIT licence, see engine/physics/LICENSE.txt), and changed.
#include "./events.h"

namespace physics {

  event::event(const structs::string& atyp, event_target* atarg):
      type(atyp)
    , target(atarg)
  {}

  void event_listener::handle(const event* eventObj) {}

  event_target::event_target() {}

  event_target* event_target::addEventListener(const structs::string& type, event_listener* listener)
  {
    structs::list<event_listener*>* listlist= listeners[type];
    if(listlist != NULL)
    {
      if(listlist->find(listener) == listlist->end()) { listlist->push_back(listener); }
    }
    return this;
  }

  event_target* event_target::removeEventListener(const structs::string& type, event_listener* listener)
  {
    structs::list<event_listener*>* listlist= listeners[type];
    if(listlist != NULL)
    {
      listlist->remove(listlist->find(listener));
    }
    return this;
  }

  bool event_target::hasEventListener(const structs::string& type, event_listener* listener)
  {
    structs::list<event_listener*>* listlist= listeners[type];
    if(listlist != NULL)
    {
      return (listlist->find(listener) != listlist->end());
    }
    return false;
  }

  bool event_target::hasAnyEventListener(const structs::string& type)
  {
    if (listeners.size() == 0){ return false; }
    structs::list<event_listener*>* listlist= listeners[type];
    return (listlist != NULL);
  }

  event_target* event_target::dispatchEvent(event* event)
  {
    structs::list<event_listener*>* listlist= listeners[event->type];
    if(listlist != NULL)
    {
      event->target = this;
      for (int li = 0; li< listlist->size(); li++ ) {
        (*listlist)[li]->handle(event);
      }
    }
    return this;
  }

}