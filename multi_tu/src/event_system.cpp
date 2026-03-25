/**
 * event_system.cpp — EventBus implementation
 *
 * Cross-TU edges:
 *   plugin_a.cpp, plugin_b.cpp → global_bus().subscribe(...)
 *   main.cpp → global_bus().publish(...) → invokes callbacks registered from other TUs
 *   EventBus::publish() → std::function targets (completely opaque to tree-sitter)
 */

#include "event_system.h"
#include <iostream>

void EventBus::subscribe(const std::string& event_name, EventCallback cb) {
    std::cout << "[EventBus::subscribe] event=" << event_name << "\n";
    listeners_[event_name].push_back(std::move(cb));
}

void EventBus::publish(const std::string& event_name, const std::string& data) {
    std::cout << "[EventBus::publish] event=" << event_name << " data=" << data << "\n";
    auto it = listeners_.find(event_name);
    if (it != listeners_.end()) {
        for (auto& cb : it->second) {
            cb(data);  // indirect call — target registered from another TU
        }
    }
}

int EventBus::listener_count(const std::string& event_name) const {
    auto it = listeners_.find(event_name);
    return (it != listeners_.end()) ? static_cast<int>(it->second.size()) : 0;
}

// Singleton global bus
EventBus& global_bus() {
    static EventBus bus;
    return bus;
}
