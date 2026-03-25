#ifndef MATH_UTILS_H
#define MATH_UTILS_H

/**
 * Cross-TU test: free functions declared here, defined in math_utils.cpp,
 * called from main.cpp and other TUs.
 * Tree-sitter sees the declaration here but must link to definitions elsewhere.
 */

// Simple free functions — defined in math_utils.cpp
int add(int a, int b);
int multiply(int a, int b);
int factorial(int n);

// Mutual recursion across TU boundary — defined in math_utils.cpp
bool is_even(int n);
bool is_odd(int n);

// Function pointer type — used cross-TU
using BinaryOp = int (*)(int, int);

// Higher-order function — defined in math_utils.cpp
int apply_op(BinaryOp op, int a, int b);

// Returns a function pointer — caller in another TU must resolve the target
BinaryOp get_operation(bool use_add);

// Inline function in header — defined here, visible in all TUs
// Tree-sitter should find this definition in the header
inline int square(int x) { return multiply(x, x); }

#endif // MATH_UTILS_H
