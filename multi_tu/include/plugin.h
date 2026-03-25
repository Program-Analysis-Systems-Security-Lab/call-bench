#ifndef PLUGIN_H
#define PLUGIN_H

#include <string>

/**
 * Cross-TU test: plugin interface declared here, implemented in separate TUs
 * (plugin_a.cpp, plugin_b.cpp), loaded/called from main.cpp.
 * This tests virtual dispatch where the concrete type is defined in a
 * completely different TU from where it's used.
 */

// ── Plugin interface ────────────────────────────────────────────────────────
class Plugin {
public:
    virtual ~Plugin() = default;
    virtual std::string name() const = 0;
    virtual void initialize() = 0;
    virtual void execute(const std::string& input) = 0;
    virtual void shutdown() = 0;
};

// ── Registration function — defined in each plugin TU ───────────────────────
// plugin_a.cpp provides this:
Plugin* create_plugin_a();

// plugin_b.cpp provides this:
Plugin* create_plugin_b();

// ── Plugin runner — defined in main.cpp ─────────────────────────────────────
void run_plugin(Plugin* p, const std::string& input);

#endif // PLUGIN_H
