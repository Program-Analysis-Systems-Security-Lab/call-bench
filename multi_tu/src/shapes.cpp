/**
 * shapes.cpp — Definitions for class hierarchy declared in shapes.h
 *
 * Cross-TU edges:
 *   main.cpp → create_shape() → Circle(), Rectangle()
 *   main.cpp → Shape::print_info() (non-virtual, through base pointer)
 *   main.cpp → Shape::area() dispatches to Circle::area() or Rectangle::area()
 *   main.cpp → Shape::clone() dispatches to Circle::clone() or Rectangle::clone()
 *   print_all_areas() → Shape::area(), Shape::name() (virtual dispatch)
 *   DrawableCircle → Circle (constructor chain), Drawable::draw(), Serializable::serialize()
 */

#include "shapes.h"
#include "math_utils.h"  // cross-TU: shapes.cpp uses math_utils functions
#include <cmath>
#include <sstream>

// ── Shape (base) ────────────────────────────────────────────────────────────

void Shape::print_info() const {
    // Non-virtual: always calls this version even through base pointer
    // But area() and name() are virtual — dispatched at runtime
    std::cout << "[Shape::print_info] " << name() << " area=" << area() << "\n";
}

// ── Circle ──────────────────────────────────────────────────────────────────

Circle::Circle(double r) : radius_(r) {
    std::cout << "[Circle::Circle] r=" << r << "\n";
}

double Circle::area() const {
    std::cout << "[Circle::area]\n";
    return 3.14159265 * radius_ * radius_;
}

std::string Circle::name() const {
    return "Circle";
}

Circle* Circle::clone() const {
    std::cout << "[Circle::clone]\n";
    return new Circle(radius_);
}

// ── Rectangle ───────────────────────────────────────────────────────────────

Rectangle::Rectangle(double w, double h) : w_(w), h_(h) {
    std::cout << "[Rectangle::Rectangle] w=" << w << " h=" << h << "\n";
    // Cross-TU call: uses multiply from math_utils
    std::cout << "  integer area approx = " << multiply(static_cast<int>(w), static_cast<int>(h)) << "\n";
}

double Rectangle::area() const {
    std::cout << "[Rectangle::area]\n";
    return w_ * h_;
}

std::string Rectangle::name() const {
    return "Rectangle";
}

Rectangle* Rectangle::clone() const {
    std::cout << "[Rectangle::clone]\n";
    return new Rectangle(w_, h_);
}

// ── DrawableCircle (multiple inheritance) ───────────────────────────────────

DrawableCircle::DrawableCircle(double r) : Circle(r) {
    std::cout << "[DrawableCircle::DrawableCircle]\n";
}

void DrawableCircle::draw() const {
    std::cout << "[DrawableCircle::draw] drawing " << name() << "\n";
    // Calls inherited Circle::area() through virtual dispatch
    std::cout << "  area = " << area() << "\n";
}

std::string DrawableCircle::serialize() const {
    std::ostringstream oss;
    oss << "{\"type\":\"" << name() << "\",\"area\":" << area() << "}";
    std::cout << "[DrawableCircle::serialize] " << oss.str() << "\n";
    return oss.str();
}

// ── Factory — returns different concrete types based on string ──────────────

std::unique_ptr<Shape> create_shape(const std::string& type, double param) {
    std::cout << "[create_shape] type=" << type << "\n";
    if (type == "circle") {
        return std::make_unique<Circle>(param);
    } else if (type == "rectangle") {
        return std::make_unique<Rectangle>(param, param * 2);
    } else if (type == "drawable_circle") {
        return std::make_unique<DrawableCircle>(param);
    }
    return nullptr;
}

// ── Iteration over polymorphic container ────────────────────────────────────

void print_all_areas(const std::vector<std::unique_ptr<Shape>>& shapes) {
    std::cout << "[print_all_areas] count=" << shapes.size() << "\n";
    for (const auto& s : shapes) {
        // Virtual dispatch: area() and name() resolve per concrete type
        std::cout << "  " << s->name() << ": " << s->area() << "\n";
    }
}
