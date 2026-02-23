/**
 * =============================================================================
 * call_graph_benchmark.cpp
 *
 * Purpose : Benchmark program for evaluating static-analysis call graph tools.
 *           Covers virtual dispatch, function pointers, templates, lambdas,
 *           std::function, CRTP, multiple/virtual inheritance, pointer
 *           aliasing, callbacks, operator overloading, and exception paths.
 *
 * Build   : g++ -std=c++17 -Wall -Wextra -O0 -o benchmark call_graph_benchmark.cpp
 *           (O0 keeps all calls visible; optimisers may inline/devirtualise)
 * =============================================================================
 */

#include <iostream>
#include <functional>
#include <memory>
#include <vector>
#include <string>
#include <stdexcept>

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 1 — Simple free functions (baseline; every tool should resolve these)
// ─────────────────────────────────────────────────────────────────────────────

void leaf_a() { std::cout << "[leaf_a]\n"; }
void leaf_b() { std::cout << "[leaf_b]\n"; }
void leaf_c() { std::cout << "[leaf_c]\n"; }

// Mutual recursion — the call graph has a cycle
void even(int n);
void odd(int n);

void even(int n) {
    if (n <= 0) return;
    std::cout << "[even] " << n << "\n";
    odd(n - 1);            // edge: even → odd
}

void odd(int n) {
    if (n <= 0) return;
    std::cout << "[odd] " << n << "\n";
    even(n - 1);           // edge: odd → even
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 2 — Function pointers
//   Corner cases: pointer stored in variable, array of pointers, passed as arg
// ─────────────────────────────────────────────────────────────────────────────

using FnPtr = void (*)();

// Call through a pointer stored in a local variable — hard for many tools
void call_via_local_ptr(bool flag) {
    FnPtr fp = flag ? leaf_a : leaf_b;   // conditional assignment
    fp();                                 // indirect call — target is flag-dependent
}

// Call through an array — tools must consider all possible array elements
void call_via_array(int index) {
    FnPtr table[] = { leaf_a, leaf_b, leaf_c };
    if (index >= 0 && index < 3)
        table[index]();                   // indirect call — target unknown statically
}

// Higher-order: function pointer passed as argument
void apply(FnPtr fn) {
    fn();                                 // indirect call — callee determined by caller
}

void higher_order_demo() {
    apply(leaf_a);                        // edge: higher_order_demo → apply → leaf_a
    apply(leaf_c);                        // edge: higher_order_demo → apply → leaf_c
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 3 — Single inheritance + virtual dispatch
//   Corner cases: base pointer to derived object, pure virtual, override
// ─────────────────────────────────────────────────────────────────────────────

struct Animal {
    virtual void speak()    = 0;          // pure virtual
    virtual void breathe()  { std::cout << "[Animal::breathe]\n"; }
    virtual ~Animal()       { std::cout << "[Animal::~Animal]\n"; }
};

struct Dog : Animal {
    void speak()   override { std::cout << "[Dog::speak]\n"; }
    // breathe() not overridden — inherited from Animal
};

struct Cat : Animal {
    void speak()   override { std::cout << "[Cat::speak]\n"; }
    void breathe() override { std::cout << "[Cat::breathe]\n"; }
};

// Call through base pointer — classic virtual dispatch
void polymorphic_call(Animal* a) {
    a->speak();             // edge target depends on runtime type
    a->breathe();           // Dog → Animal::breathe, Cat → Cat::breathe
}

void single_inheritance_demo() {
    Dog d;
    Cat c;
    polymorphic_call(&d);
    polymorphic_call(&c);
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 4 — Multiple inheritance
//   Corner cases: ambiguous method resolution, base-class method calls
// ─────────────────────────────────────────────────────────────────────────────

struct Flyable {
    virtual void fly()   { std::cout << "[Flyable::fly]\n"; }
    virtual ~Flyable()   = default;
};

struct Swimmable {
    virtual void swim()  { std::cout << "[Swimmable::swim]\n"; }
    virtual ~Swimmable() = default;
};

struct Duck : Animal, Flyable, Swimmable {
    void speak() override { std::cout << "[Duck::speak]\n"; }
    void fly()   override { std::cout << "[Duck::fly]\n"; }
    void swim()  override { std::cout << "[Duck::swim]\n"; }
};

void multiple_inheritance_demo() {
    Duck duck;

    Animal*    a = &duck;
    Flyable*   f = &duck;
    Swimmable* s = &duck;

    a->speak();             // → Duck::speak
    f->fly();               // → Duck::fly
    s->swim();              // → Duck::swim
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 5 — Virtual inheritance (diamond problem)
//   Corner cases: shared base, thunks, vtable offsets
// ─────────────────────────────────────────────────────────────────────────────

struct Base {
    virtual void identify() { std::cout << "[Base::identify]\n"; }
    virtual ~Base() = default;
};

struct LeftMid  : virtual Base {
    void identify() override { std::cout << "[LeftMid::identify]\n"; }
};

struct RightMid : virtual Base {
    void identify() override { std::cout << "[RightMid::identify]\n"; }
};

// Diamond: both LeftMid and RightMid virtually inherit Base.
// Diamond must override identify() to resolve the ambiguity.
struct Diamond : LeftMid, RightMid {
    void identify() override { std::cout << "[Diamond::identify]\n"; }
};

void diamond_demo() {
    Diamond   d;
    Base*     b  = &d;
    LeftMid*  lm = &d;
    RightMid* rm = &d;

    b->identify();          // → Diamond::identify
    lm->identify();         // → Diamond::identify
    rm->identify();         // → Diamond::identify
    d.LeftMid::identify();  // non-virtual explicit call → LeftMid::identify
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 6 — CRTP (Curiously Recurring Template Pattern)
//   Static polymorphism — all calls resolved at compile time,
//   but a naive call-graph tool may miss them
// ─────────────────────────────────────────────────────────────────────────────

template <typename Derived>
struct CRTPBase {
    // Calls Derived::impl() — resolved at compile time, no virtual table
    void interface() {
        static_cast<Derived*>(this)->impl();   // static dispatch
    }
    void common() { std::cout << "[CRTPBase::common]\n"; }
};

struct CRTPChild : CRTPBase<CRTPChild> {
    void impl() { std::cout << "[CRTPChild::impl]\n"; }
};

struct CRTPOther : CRTPBase<CRTPOther> {
    void impl() { std::cout << "[CRTPOther::impl]\n"; }
};

void crtp_demo() {
    CRTPChild c;
    CRTPOther o;
    c.interface();          // → CRTPChild::impl
    o.interface();          // → CRTPOther::impl
    c.common();
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 7 — Templates (non-CRTP)
//   Corner cases: each instantiation generates a distinct call edge
// ─────────────────────────────────────────────────────────────────────────────

template <typename T>
void process(T& obj) {
    obj.action();           // call graph edge depends on T — one per instantiation
}

struct TypeA { void action() { std::cout << "[TypeA::action]\n"; } };
struct TypeB { void action() { std::cout << "[TypeB::action]\n"; } };

void template_demo() {
    TypeA a;
    TypeB b;
    process(a);             // instantiation: process<TypeA> → TypeA::action
    process(b);             // instantiation: process<TypeB> → TypeB::action
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 8 — std::function and lambdas
//   Corner cases: type-erased callable, captured state, stored lambda
// ─────────────────────────────────────────────────────────────────────────────

void run_callback(const std::function<void()>& cb) {
    cb();                   // indirect call through std::function — hardest for tools
}

void lambda_demo() {
    // Stateless lambda — may be resolved by some tools
    auto stateless = []() { std::cout << "[lambda stateless]\n"; };
    run_callback(stateless);

    // Lambda capturing local variable
    int counter = 0;
    auto stateful = [&counter]() {
        ++counter;
        std::cout << "[lambda stateful] counter=" << counter << "\n";
    };
    run_callback(stateful);

    // Lambda stored in std::function variable
    std::function<void()> stored = []() { std::cout << "[lambda stored]\n"; };
    stored();               // indirect call through std::function wrapper

    // std::function holding a free function pointer
    std::function<void()> wrapping_free = leaf_b;
    wrapping_free();        // → leaf_b (some tools resolve this)
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 9 — Operator overloading
//   Corner cases: operator() (functor), operator+, call via operator syntax
// ─────────────────────────────────────────────────────────────────────────────

struct Multiplier {
    int factor;
    explicit Multiplier(int f) : factor(f) {}
    int operator()(int x) const {          // functor — call via operator()
        std::cout << "[Multiplier::operator()] " << x * factor << "\n";
        return x * factor;
    }
};

struct Vec2 {
    float x, y;
    // operator+ — call graph edge from any addition expression
    Vec2 operator+(const Vec2& other) const {
        std::cout << "[Vec2::operator+]\n";
        return { x + other.x, y + other.y };
    }
    // Conversion operator
    explicit operator std::string() const {
        return "(" + std::to_string(x) + "," + std::to_string(y) + ")";
    }
};

void operator_demo() {
    Multiplier m(3);
    m(7);                   // → Multiplier::operator()(7)

    Vec2 a{1.0f, 2.0f}, b{3.0f, 4.0f};
    Vec2 c = a + b;         // → Vec2::operator+
    std::cout << static_cast<std::string>(c) << "\n";  // → Vec2::operator std::string
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 10 — Pointer aliasing and indirect calls through aliases
//   Corner cases: two pointers to same object, pointer cast between types
// ─────────────────────────────────────────────────────────────────────────────

void alias_demo() {
    Dog dog;

    // Two pointers to the same object — both should resolve to Dog::speak
    Animal* p1 = &dog;
    Animal* p2 = p1;        // alias
    p1->speak();            // → Dog::speak
    p2->speak();            // → Dog::speak (same target, different pointer variable)

    // Pointer stored in a container — tools must track element types
    std::vector<Animal*> zoo;
    zoo.push_back(new Dog());
    zoo.push_back(new Cat());
    for (Animal* a : zoo) {
        a->speak();         // → Dog::speak or Cat::speak depending on element
        a->breathe();
    }
    for (Animal* a : zoo) delete a;

    // unique_ptr — smart pointer wrapping a polymorphic object
    std::unique_ptr<Animal> up = std::make_unique<Cat>();
    up->speak();            // → Cat::speak (through operator-> on unique_ptr)
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 11 — Constructor and destructor call chains
//   Corner cases: base ctor called before derived, virtual dtor, delegating ctor
// ─────────────────────────────────────────────────────────────────────────────

struct Resource {
    std::string name;
    explicit Resource(const std::string& n) : name(n) {
        std::cout << "[Resource::Resource] " << name << "\n";
    }
    ~Resource() {
        std::cout << "[Resource::~Resource] " << name << "\n";
    }
};

struct Owner {
    Resource r1;
    Resource r2;

    // Delegating constructor — calls the two-arg constructor
    Owner() : Owner("alpha", "beta") {
        std::cout << "[Owner::Owner (delegating)]\n";
    }

    Owner(const std::string& a, const std::string& b) : r1(a), r2(b) {
        std::cout << "[Owner::Owner (primary)]\n";
    }

    ~Owner() { std::cout << "[Owner::~Owner]\n"; }
};

void ctor_dtor_demo() {
    Owner o;   // delegating ctor → primary ctor → Resource(alpha) → Resource(beta)
               // destructor order: ~Owner → ~Resource(beta) → ~Resource(alpha)
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 12 — Exception handling paths
//   Corner cases: calls inside try/catch, calls in destructors during unwind
// ─────────────────────────────────────────────────────────────────────────────

struct Guard {
    std::string tag;
    explicit Guard(const std::string& t) : tag(t) {}
    ~Guard() {
        // Called during stack unwind — tools must track this path
        std::cout << "[Guard::~Guard] " << tag << "\n";
        leaf_c();           // call from destructor during unwind
    }
};

void may_throw(bool should_throw) {
    Guard g("scope");       // destructor fires on both normal and exceptional exit
    leaf_a();
    if (should_throw)
        throw std::runtime_error("demo exception");
    leaf_b();
}

void exception_demo() {
    try {
        may_throw(false);   // normal path:    leaf_a → leaf_b → ~Guard → leaf_c
    } catch (...) {}

    try {
        may_throw(true);    // exceptional path: leaf_a → throw → ~Guard → leaf_c
    } catch (const std::runtime_error& e) {
        std::cout << "[caught] " << e.what() << "\n";
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 13 — Static and class methods
//   Corner cases: static method, non-virtual method through base pointer,
//                 explicit scope resolution
// ─────────────────────────────────────────────────────────────────────────────

struct Registry {
    static int count;

    static void register_entry() {        // static — called without object
        ++count;
        std::cout << "[Registry::register_entry] count=" << count << "\n";
    }

    static void reset() {
        count = 0;
        std::cout << "[Registry::reset]\n";
    }
};

int Registry::count = 0;

struct ChildRegistry : Registry {
    void log() {
        Registry::register_entry();       // explicit base-class call — not virtual dispatch
        std::cout << "[ChildRegistry::log]\n";
    }
};

void static_method_demo() {
    Registry::register_entry();           // direct static call
    Registry::register_entry();
    ChildRegistry cr;
    cr.log();                             // → Registry::register_entry (explicit scope)
    Registry::reset();
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 14 — Callbacks stored in data structures
//   Corner cases: vector of std::function, map of callbacks
// ─────────────────────────────────────────────────────────────────────────────

struct EventBus {
    std::vector<std::function<void(const std::string&)>> listeners;

    void subscribe(std::function<void(const std::string&)> cb) {
        listeners.push_back(std::move(cb));
    }

    void publish(const std::string& event) {
        for (auto& cb : listeners)
            cb(event);                    // indirect call — target determined at runtime
    }
};

void event_handler_a(const std::string& e) {
    std::cout << "[handler_a] event=" << e << "\n";
}

void event_handler_b(const std::string& e) {
    std::cout << "[handler_b] event=" << e << "\n";
}

void callback_store_demo() {
    EventBus bus;
    bus.subscribe(event_handler_a);
    bus.subscribe(event_handler_b);
    bus.subscribe([](const std::string& e) {
        std::cout << "[lambda handler] event=" << e << "\n";
    });
    bus.publish("tick");
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 15 — Covariant return types
//   Corner cases: overriding with a more-derived return type
// ─────────────────────────────────────────────────────────────────────────────

struct Shape {
    virtual Shape* clone() const {
        std::cout << "[Shape::clone]\n";
        return new Shape(*this);
    }
    virtual ~Shape() = default;
};

struct Circle : Shape {
    // Covariant return — returns Circle* instead of Shape*
    Circle* clone() const override {
        std::cout << "[Circle::clone]\n";
        return new Circle(*this);
    }
};

void covariant_demo() {
    Shape*  s = new Circle();
    Shape*  s2 = s->clone();              // → Circle::clone (covariant dispatch)
    Circle* c  = static_cast<Circle*>(s);
    Circle* c2 = c->clone();              // → Circle::clone (static type known)
    delete s; delete s2; delete c2;
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 16 — Non-virtual non-overriding call through base pointer (hiding)
//   Corner cases: name hiding vs. overriding — tools must distinguish
// ─────────────────────────────────────────────────────────────────────────────

struct BaseHide {
    void non_virtual() { std::cout << "[BaseHide::non_virtual]\n"; }
    virtual void virt() { std::cout << "[BaseHide::virt]\n"; }
};

struct DerivedHide : BaseHide {
    // Hides, does NOT override — no virtual keyword on non_virtual()
    void non_virtual() { std::cout << "[DerivedHide::non_virtual]\n"; }
    void virt() override { std::cout << "[DerivedHide::virt]\n"; }
};

void hiding_demo() {
    DerivedHide d;
    BaseHide*   b = &d;

    b->non_virtual();       // → BaseHide::non_virtual  (static dispatch — hidden)
    b->virt();              // → DerivedHide::virt       (dynamic dispatch — overridden)
    d.non_virtual();        // → DerivedHide::non_virtual (static type is DerivedHide)
}

// ─────────────────────────────────────────────────────────────────────────────
// SECTION 17 — Deep direct call chains (depth = 5, ≥ 4 functions per depth)
//
//   Call graph shape (each node fans out to 4 children at the next depth):
//
//   depth_1_entry
//   ├── depth_1_a ──► depth_2_aa ──► depth_3_aaa ──► depth_4_aaaa ──► depth_5_aaaaa
//   │                              │                 ├── depth_4_aaab ──► depth_5_aaaba …
//   │                              │                 ├── depth_4_aaac ──► depth_5_aaaca …
//   │                              │                 └── depth_4_aaad ──► depth_5_aaada …
//   │                 ├── depth_2_ab ──► (similar 4-wide subtree)
//   │                 ├── depth_2_ac ──► …
//   │                 └── depth_2_ad ──► …
//   ├── depth_1_b ──► depth_2_ba … (mirrored structure)
//   ├── depth_1_c ──► depth_2_ca …
//   └── depth_1_d ──► depth_2_da …
//
//   Total unique nodes: 4 + 4 + 4 + 4 + 4 = 20 (one representative chain shown;
//   all four branches at each depth are independent functions).
//   A correct call graph must track all 20 nodes and their parent → child edges.
// ─────────────────────────────────────────────────────────────────────────────

// ── Depth 5 — leaf functions (no further calls) ──────────────────────────────

void depth_5_a() { std::cout << "  [D5-a] leaf\n"; }
void depth_5_b() { std::cout << "  [D5-b] leaf\n"; }
void depth_5_c() { std::cout << "  [D5-c] leaf\n"; }
void depth_5_d() { std::cout << "  [D5-d] leaf\n"; }

// ── Depth 4 — each calls all four depth-5 functions ─────────────────────────

// Branch A: called from depth_3_a
void depth_4_a() {
    std::cout << " [D4-a]\n";
    depth_5_a();   // D4-a → D5-a
    depth_5_b();   // D4-a → D5-b
    depth_5_c();   // D4-a → D5-c
    depth_5_d();   // D4-a → D5-d
}

// Branch B: called from depth_3_b
void depth_4_b() {
    std::cout << " [D4-b]\n";
    depth_5_b();   // D4-b → D5-b
    depth_5_c();   // D4-b → D5-c
    depth_5_d();   // D4-b → D5-d
    depth_5_a();   // D4-b → D5-a  (different order — tests edge deduplication)
}

// Branch C: called from depth_3_c
void depth_4_c() {
    std::cout << " [D4-c]\n";
    depth_5_c();   // D4-c → D5-c
    depth_5_d();   // D4-c → D5-d
    depth_5_a();   // D4-c → D5-a
    depth_5_b();   // D4-c → D5-b
}

// Branch D: called from depth_3_d
void depth_4_d() {
    std::cout << " [D4-d]\n";
    depth_5_d();   // D4-d → D5-d
    depth_5_a();   // D4-d → D5-a
    depth_5_b();   // D4-d → D5-b
    depth_5_c();   // D4-d → D5-c
}

// ── Depth 3 — each calls all four depth-4 functions ─────────────────────────

void depth_3_a() {
    std::cout << "[D3-a]\n";
    depth_4_a();   // D3-a → D4-a
    depth_4_b();   // D3-a → D4-b
    depth_4_c();   // D3-a → D4-c
    depth_4_d();   // D3-a → D4-d
}

void depth_3_b() {
    std::cout << "[D3-b]\n";
    depth_4_b();   // D3-b → D4-b
    depth_4_c();   // D3-b → D4-c
    depth_4_d();   // D3-b → D4-d
    depth_4_a();   // D3-b → D4-a
}

void depth_3_c() {
    std::cout << "[D3-c]\n";
    depth_4_c();   // D3-c → D4-c
    depth_4_d();   // D3-c → D4-d
    depth_4_a();   // D3-c → D4-a
    depth_4_b();   // D3-c → D4-b
}

void depth_3_d() {
    std::cout << "[D3-d]\n";
    depth_4_d();   // D3-d → D4-d
    depth_4_a();   // D3-d → D4-a
    depth_4_b();   // D3-d → D4-b
    depth_4_c();   // D3-d → D4-c
}

// ── Depth 2 — each calls all four depth-3 functions ─────────────────────────

void depth_2_a() {
    std::cout << "[D2-a]\n";
    depth_3_a();   // D2-a → D3-a
    depth_3_b();   // D2-a → D3-b
    depth_3_c();   // D2-a → D3-c
    depth_3_d();   // D2-a → D3-d
}

void depth_2_b() {
    std::cout << "[D2-b]\n";
    depth_3_b();   // D2-b → D3-b
    depth_3_c();   // D2-b → D3-c
    depth_3_d();   // D2-b → D3-d
    depth_3_a();   // D2-b → D3-a
}

void depth_2_c() {
    std::cout << "[D2-c]\n";
    depth_3_c();   // D2-c → D3-c
    depth_3_d();   // D2-c → D3-d
    depth_3_a();   // D2-c → D3-a
    depth_3_b();   // D2-c → D3-b
}

void depth_2_d() {
    std::cout << "[D2-d]\n";
    depth_3_d();   // D2-d → D3-d
    depth_3_a();   // D2-d → D3-a
    depth_3_b();   // D2-d → D3-b
    depth_3_c();   // D2-d → D3-c
}

// ── Depth 1 — each calls all four depth-2 functions ─────────────────────────

void depth_1_a() {
    std::cout << "[D1-a]\n";
    depth_2_a();   // D1-a → D2-a
    depth_2_b();   // D1-a → D2-b
    depth_2_c();   // D1-a → D2-c
    depth_2_d();   // D1-a → D2-d
}

void depth_1_b() {
    std::cout << "[D1-b]\n";
    depth_2_b();   // D1-b → D2-b
    depth_2_c();   // D1-b → D2-c
    depth_2_d();   // D1-b → D2-d
    depth_2_a();   // D1-b → D2-a
}

void depth_1_c() {
    std::cout << "[D1-c]\n";
    depth_2_c();   // D1-c → D2-c
    depth_2_d();   // D1-c → D2-d
    depth_2_a();   // D1-c → D2-a
    depth_2_b();   // D1-c → D2-b
}

void depth_1_d() {
    std::cout << "[D1-d]\n";
    depth_2_d();   // D1-d → D2-d
    depth_2_a();   // D1-d → D2-a
    depth_2_b();   // D1-d → D2-b
    depth_2_c();   // D1-d → D2-c
}

// ── Entry point for Section 17 ───────────────────────────────────────────────
void depth_chain_demo() {
    // All four depth-1 functions called — entry fans out immediately to width 4
    depth_1_a();   // depth_chain_demo → D1-a → D2-{a,b,c,d} → D3-… → D4-… → D5-…
    depth_1_b();
    depth_1_c();
    depth_1_d();
}

// ─────────────────────────────────────────────────────────────────────────────
// MAIN — drives all sections in order
// ─────────────────────────────────────────────────────────────────────────────

int main() {
    auto section = [](const char* title) {
        std::cout << "\n══ " << title << " ══\n";
    };

    section("1. Free functions + mutual recursion");
    leaf_a(); leaf_b(); leaf_c();
    even(3);

    section("2. Function pointers");
    call_via_local_ptr(true);
    call_via_local_ptr(false);
    call_via_array(0);
    call_via_array(2);
    higher_order_demo();

    section("3. Single inheritance + virtual dispatch");
    single_inheritance_demo();

    section("4. Multiple inheritance");
    multiple_inheritance_demo();

    section("5. Virtual inheritance (diamond)");
    diamond_demo();

    section("6. CRTP (static polymorphism)");
    crtp_demo();

    section("7. Templates");
    template_demo();

    section("8. std::function + lambdas");
    lambda_demo();

    section("9. Operator overloading");
    operator_demo();

    section("10. Pointer aliasing");
    alias_demo();

    section("11. Constructor / destructor chains");
    ctor_dtor_demo();

    section("12. Exception paths");
    exception_demo();

    section("13. Static methods + explicit scope resolution");
    static_method_demo();

    section("14. Callbacks in data structures");
    callback_store_demo();

    section("15. Covariant return types");
    covariant_demo();

    section("16. Name hiding vs. overriding");
    hiding_demo();

    section("17. Deep direct call chains (depth=5, width=4)");
    depth_chain_demo();

    return 0;
}
