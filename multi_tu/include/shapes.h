#ifndef SHAPES_H
#define SHAPES_H

#include <iostream>
#include <memory>
#include <string>
#include <vector>

/**
 * Cross-TU test: class hierarchy declared here, methods defined in shapes.cpp,
 * instantiated and used polymorphically in main.cpp.
 * Tree-sitter must correlate declarations here with definitions in shapes.cpp.
 */

// ── Abstract base ───────────────────────────────────────────────────────────
class Shape {
public:
    virtual ~Shape() = default;
    virtual double area() const = 0;
    virtual std::string name() const = 0;

    // Non-virtual — static dispatch even through base pointer
    void print_info() const;

    // Covariant clone — overridden in derived classes
    virtual Shape* clone() const = 0;
};

// ── Derived: Circle — defined in shapes.cpp ─────────────────────────────────
class Circle : public Shape {
    double radius_;
public:
    explicit Circle(double r);
    double area() const override;
    std::string name() const override;
    Circle* clone() const override;  // covariant return
};

// ── Derived: Rectangle — defined in shapes.cpp ─────────────────────────────
class Rectangle : public Shape {
    double w_, h_;
public:
    Rectangle(double w, double h);
    double area() const override;
    std::string name() const override;
    Rectangle* clone() const override;  // covariant return
};

// ── Multiple inheritance ────────────────────────────────────────────────────
class Drawable {
public:
    virtual ~Drawable() = default;
    virtual void draw() const = 0;
};

class Serializable {
public:
    virtual ~Serializable() = default;
    virtual std::string serialize() const = 0;
};

// Inherits Shape + Drawable + Serializable — defined in shapes.cpp
class DrawableCircle : public Circle, public Drawable, public Serializable {
public:
    explicit DrawableCircle(double r);
    void draw() const override;
    std::string serialize() const override;
};

// ── Factory function — returns polymorphic pointer, defined in shapes.cpp ───
std::unique_ptr<Shape> create_shape(const std::string& type, double param);

// ── Free function operating on shapes — defined in shapes.cpp ───────────────
void print_all_areas(const std::vector<std::unique_ptr<Shape>>& shapes);

#endif // SHAPES_H
