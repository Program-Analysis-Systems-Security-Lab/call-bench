#ifndef EVENT_SYSTEM_H
#define EVENT_SYSTEM_H

#include <functional>
#include <string>
#include <vector>
#include <map>

/**
 * Cross-TU test: callbacks and std::function.
 * EventBus defined here + event_system.cpp. Handlers registered from
 * plugin_a.cpp and plugin_b.cpp, dispatched from main.cpp.
 * Tree-sitter cannot resolve std::function targets or cross-TU registration.
 */

// Callback type
using EventCallback = std::function<void(const std::string& event_data)>;

class EventBus {
    std::map<std::string, std::vector<EventCallback>> listeners_;
public:
    void subscribe(const std::string& event_name, EventCallback cb);
    void publish(const std::string& event_name, const std::string& data);
    int listener_count(const std::string& event_name) const;
};

// Global event bus — defined in event_system.cpp
EventBus& global_bus();

#endif // EVENT_SYSTEM_H
