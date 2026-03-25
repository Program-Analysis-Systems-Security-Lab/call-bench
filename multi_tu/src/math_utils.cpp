/**
 * math_utils.cpp — Definitions for free functions declared in math_utils.h
 *
 * Cross-TU edges:
 *   main.cpp → add(), multiply(), factorial(), is_even(), apply_op(), get_operation()
 *   math_utils.h (inline square()) → multiply()
 *   is_even() ↔ is_odd() (mutual recursion within this TU)
 *   get_operation() returns pointer to add or multiply (resolved at call site in another TU)
 */

#include "math_utils.h"
#include <iostream>

int add(int a, int b) {
    std::cout << "[add] " << a << " + " << b << "\n";
    return a + b;
}

int multiply(int a, int b) {
    std::cout << "[multiply] " << a << " * " << b << "\n";
    return a * b;
}

int factorial(int n) {
    std::cout << "[factorial] n=" << n << "\n";
    if (n <= 1) return 1;
    return multiply(n, factorial(n - 1));  // edge: factorial → multiply, factorial → factorial
}

bool is_even(int n) {
    if (n == 0) return true;
    return is_odd(n - 1);   // edge: is_even → is_odd (mutual recursion)
}

bool is_odd(int n) {
    if (n == 0) return false;
    return is_even(n - 1);  // edge: is_odd → is_even (mutual recursion)
}

int apply_op(BinaryOp op, int a, int b) {
    std::cout << "[apply_op]\n";
    return op(a, b);  // indirect call — target depends on what caller passed
}

BinaryOp get_operation(bool use_add) {
    // Returns function pointer — caller must resolve target
    return use_add ? &add : &multiply;
}
