/**
 * plugin_b.cpp — Concrete plugin implementation B
 *
 * Cross-TU edges:
 *   main.cpp → create_plugin_b() → PluginB constructor
 *   main.cpp → run_plugin() → Plugin::execute() → PluginB::execute()
 *   PluginB::initialize() → global_bus().subscribe() (cross-TU callback registration)
 *   PluginB::execute() → shapes.cpp functions (cross-TU)
 *   PluginB::execute() → math_utils functions (cross-TU)
 *   PluginB's event handler → invoked from EventBus::publish() in another TU
 */

#include "plugin.h"
#include "event_system.h"
#include "shapes.h"
#include "math_utils.h"
#include <iostream>
#include <vector>
#include <memory>

namespace {

class PluginB : public Plugin {
    std::vector<std::unique_ptr<Shape>> shapes_;

public:
    std::string name() const override {
        return "PluginB";
    }

    void initialize() override {
        std::cout << "[PluginB::initialize]\n";

        // Cross-TU: register callback on the global event bus
        global_bus().subscribe("compute", [](const std::string& data) {
            std::cout << "[PluginB handler] received: " << data << "\n";
            // Cross-TU call to math_utils
            int result = multiply(6, 7);
            std::cout << "[PluginB handler] multiply result: " << result << "\n";
        });

        global_bus().subscribe("shape_request", [this](const std::string& data) {
            std::cout << "[PluginB shape handler] creating shape: " << data << "\n";
            // Cross-TU: factory function from shapes.cpp
            auto shape = create_shape(data, 5.0);
            if (shape) {
                shape->print_info();   // non-virtual through base
                shapes_.push_back(std::move(shape));
            }
        });
    }

    void execute(const std::string& input) override {
        std::cout << "[PluginB::execute] input=" << input << "\n";

        // Cross-TU: create shapes via factory
        shapes_.push_back(create_shape("circle", 3.0));
        shapes_.push_back(create_shape("rectangle", 4.0));

        // Cross-TU: iterate and dispatch virtually
        print_all_areas(shapes_);

        // Cross-TU: use math_utils
        BinaryOp op = get_operation(false);  // gets &multiply
        int result = apply_op(op, 8, 9);     // indirect call → multiply
        std::cout << "[PluginB::execute] apply_op result: " << result << "\n";

        // Cross-TU: inline function from header calls multiply()
        int sq = square(7);
        std::cout << "[PluginB::execute] square(7)=" << sq << "\n";
    }

    void shutdown() override {
        std::cout << "[PluginB::shutdown]\n";
        shapes_.clear();
    }
};

}  // anonymous namespace

Plugin* create_plugin_b() {
    return new PluginB();
}
