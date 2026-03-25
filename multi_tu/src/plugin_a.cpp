/**
 * plugin_a.cpp — Concrete plugin implementation A
 *
 * Cross-TU edges:
 *   main.cpp → create_plugin_a() → PluginA constructor
 *   main.cpp → run_plugin() → Plugin::execute() → PluginA::execute()
 *   PluginA::initialize() → global_bus().subscribe() (cross-TU callback registration)
 *   PluginA::execute() → ConsoleLogger::instance().log() (cross-TU)
 *   PluginA's event handler → invoked from EventBus::publish() in yet another TU
 */

#include "plugin.h"
#include "event_system.h"
#include "logger.h"
#include "math_utils.h"
#include <iostream>

namespace {

class PluginA : public Plugin {
public:
    std::string name() const override {
        return "PluginA";
    }

    void initialize() override {
        std::cout << "[PluginA::initialize]\n";

        // Cross-TU: register callback on the global event bus
        // This callback will be invoked from main.cpp via EventBus::publish()
        global_bus().subscribe("compute", [](const std::string& data) {
            std::cout << "[PluginA handler] received: " << data << "\n";
            // Cross-TU call to math_utils
            int result = add(3, 4);
            std::cout << "[PluginA handler] add result: " << result << "\n";
        });

        global_bus().subscribe("log", [](const std::string& data) {
            std::cout << "[PluginA log handler] " << data << "\n";
            ConsoleLogger::instance().log("PluginA: " + data);
        });
    }

    void execute(const std::string& input) override {
        std::cout << "[PluginA::execute] input=" << input << "\n";
        // Cross-TU call to math_utils
        int f = factorial(5);
        std::cout << "[PluginA::execute] factorial(5)=" << f << "\n";

        // Cross-TU call to logger
        ConsoleLogger::instance().log("PluginA executed with: " + input);
    }

    void shutdown() override {
        std::cout << "[PluginA::shutdown]\n";
    }
};

}  // anonymous namespace

Plugin* create_plugin_a() {
    return new PluginA();
}
