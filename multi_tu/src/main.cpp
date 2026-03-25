/**
 * =============================================================================
 * main.cpp — Multi-TU Call Graph Benchmark
 *
 * Purpose: Evaluate static-analysis call graph tools (especially tree-sitter)
 *          on their ability to resolve calls across translation unit boundaries.
 *
 * Key cross-TU challenges tested:
 *   1. Free function calls (declaration in .h, definition in .cpp, call in main)
 *   2. Virtual dispatch (class in .h, methods in shapes.cpp, used here)
 *   3. Factory pattern (create_shape returns polymorphic ptr from another TU)
 *   4. Function pointers returned from another TU
 *   5. Callbacks registered in plugin TUs, invoked via event bus here
 *   6. CRTP templates instantiated across TU boundaries
 *   7. Inline header functions calling out-of-line functions
 *   8. Anonymous namespace classes (plugins) accessed only via factory functions
 *   9. Cross-TU constructor/destructor chains
 *  10. Multiple inheritance with methods defined in separate TU
 *
 * Build: see Makefile
 * =============================================================================
 */

#include "math_utils.h"
#include "shapes.h"
#include "event_system.h"
#include "logger.h"
#include "plugin.h"

#include <iostream>
#include <memory>
#include <vector>

// ── Helper ──────────────────────────────────────────────────────────────────

static void section(const char* title) {
    std::cout << "\n══ " << title << " ══\n";
}

// Plugin runner — declared in plugin.h, defined here
void run_plugin(Plugin* p, const std::string& input) {
    std::cout << "[run_plugin] " << p->name() << "\n";
    p->initialize();  // virtual dispatch → PluginA or PluginB initialize
    p->execute(input); // virtual dispatch → PluginA or PluginB execute
    p->shutdown();     // virtual dispatch → PluginA or PluginB shutdown
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 1 — Cross-TU free function calls
// ─────────────────────────────────────────────────────────────────────────────

void test_math_utils() {
    section("1. Cross-TU free function calls");

    // Direct calls to functions defined in math_utils.cpp
    int sum = add(10, 20);
    std::cout << "  sum = " << sum << "\n";

    int prod = multiply(5, 6);
    std::cout << "  prod = " << prod << "\n";

    int fact = factorial(4);
    std::cout << "  fact = " << fact << "\n";

    // Mutual recursion across TU
    std::cout << "  is_even(4) = " << is_even(4) << "\n";
    std::cout << "  is_odd(3) = " << is_odd(3) << "\n";

    // Inline function in header calling out-of-line function
    int sq = square(5);  // header inline → multiply() in math_utils.cpp
    std::cout << "  square(5) = " << sq << "\n";
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 2 — Cross-TU function pointers
// ─────────────────────────────────────────────────────────────────────────────

void test_function_pointers() {
    section("2. Cross-TU function pointers");

    // Direct higher-order call
    int r1 = apply_op(add, 3, 4);
    std::cout << "  apply_op(add, 3, 4) = " << r1 << "\n";

    int r2 = apply_op(multiply, 3, 4);
    std::cout << "  apply_op(multiply, 3, 4) = " << r2 << "\n";

    // Function pointer returned from another TU
    BinaryOp op = get_operation(true);  // returns &add
    int r3 = op(10, 20);               // indirect call to add()
    std::cout << "  get_operation(true)(10,20) = " << r3 << "\n";

    op = get_operation(false);          // returns &multiply
    int r4 = op(10, 20);               // indirect call to multiply()
    std::cout << "  get_operation(false)(10,20) = " << r4 << "\n";

    // Store function pointer returned cross-TU, pass to another cross-TU function
    int r5 = apply_op(get_operation(true), 7, 8);
    std::cout << "  chained: " << r5 << "\n";
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 3 — Cross-TU virtual dispatch + factory
// ─────────────────────────────────────────────────────────────────────────────

void test_shapes() {
    section("3. Cross-TU virtual dispatch + factory");

    // Factory in shapes.cpp returns polymorphic objects
    auto c = create_shape("circle", 5.0);
    auto r = create_shape("rectangle", 3.0);

    // Virtual dispatch — concrete methods in shapes.cpp
    c->print_info();  // non-virtual → Shape::print_info → virtual area(), name()
    r->print_info();

    // Covariant clone
    Shape* cloned = c->clone();  // → Circle::clone (covariant)
    cloned->print_info();
    delete cloned;

    // Container of polymorphic objects
    std::vector<std::unique_ptr<Shape>> shapes;
    shapes.push_back(create_shape("circle", 1.0));
    shapes.push_back(create_shape("rectangle", 2.0));
    shapes.push_back(create_shape("circle", 3.0));
    print_all_areas(shapes);  // iterates, virtual dispatch per element

    // Multiple inheritance
    auto dc = create_shape("drawable_circle", 4.0);
    // Dynamic cast to access Drawable/Serializable interfaces
    if (auto* drawable = dynamic_cast<Drawable*>(dc.get())) {
        drawable->draw();  // → DrawableCircle::draw
    }
    if (auto* serializable = dynamic_cast<Serializable*>(dc.get())) {
        serializable->serialize();  // → DrawableCircle::serialize
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 4 — Cross-TU CRTP + template instantiation
// ─────────────────────────────────────────────────────────────────────────────

void test_logger() {
    section("4. Cross-TU CRTP + templates");

    // ConsoleLogger singleton — defined in logger.cpp
    ConsoleLogger& cl = ConsoleLogger::instance();
    cl.log("hello from main");        // CRTP: log() → ConsoleLogger::write()
    cl.log_with_prefix("MAIN", "test"); // log_with_prefix() → log() → write()

    // FileLogger — constructor and write() in logger.cpp
    FileLogger fl("output.log");
    fl.log("file message");           // CRTP: log() → FileLogger::write()

    // Template instantiated here in main.cpp — calls methods defined in logger.cpp
    log_and_process(cl, "data-from-main");
    log_and_process(fl, "file-data");

    // Function pointer filter — defined in logger.cpp
    filtered_log(cl, accept_all, "INFO: all good");
    filtered_log(cl, reject_debug, "DEBUG: should be rejected");
    filtered_log(cl, reject_debug, "INFO: should pass");
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 5 — Cross-TU plugins + event bus
// ─────────────────────────────────────────────────────────────────────────────

void test_plugins() {
    section("5. Cross-TU plugins + event bus");

    // Create plugins — factory functions in plugin_a.cpp, plugin_b.cpp
    std::unique_ptr<Plugin> pa(create_plugin_a());
    std::unique_ptr<Plugin> pb(create_plugin_b());

    // Run plugins — virtual dispatch to anonymous-namespace classes
    run_plugin(pa.get(), "alpha");
    run_plugin(pb.get(), "beta");

    // Now publish events — callbacks registered inside plugin initialize()
    // will be invoked here. The event bus is in event_system.cpp, callbacks
    // were registered from plugin_a.cpp and plugin_b.cpp.
    section("5b. Cross-TU event dispatch");
    global_bus().publish("compute", "42");
    global_bus().publish("log", "cross-tu message");
    global_bus().publish("shape_request", "circle");
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 6 — Cross-TU constructor/destructor chains
// ─────────────────────────────────────────────────────────────────────────────

void test_lifetime() {
    section("6. Cross-TU constructor/destructor chains");

    {
        // DrawableCircle: ctor chain crosses TUs
        // DrawableCircle(r) → Circle(r) [shapes.cpp] → Shape() [implicit]
        auto dc = std::make_unique<DrawableCircle>(10.0);
        dc->draw();
        dc->serialize();
        // Destructor chain: ~DrawableCircle → ~Circle → ~Shape, ~Drawable, ~Serializable
    }
    std::cout << "  (destructors ran)\n";

    {
        // Container of shapes — dtors dispatched virtually
        std::vector<std::unique_ptr<Shape>> v;
        v.push_back(create_shape("circle", 1.0));
        v.push_back(create_shape("rectangle", 2.0));
        // ~vector → ~unique_ptr → virtual ~Shape → ~Circle or ~Rectangle
    }
    std::cout << "  (container destructors ran)\n";
}

// ─────────────────────────────────────────────────────────────────────────────
// MAIN
// ─────────────────────────────────────────────────────────────────────────────

int main() {
    test_math_utils();
    test_function_pointers();
    test_shapes();
    test_logger();
    test_plugins();
    test_lifetime();

    std::cout << "\n══ Done ══\n";
    return 0;
}
