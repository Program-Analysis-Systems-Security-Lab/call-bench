CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O0 -g
INCLUDES = -Iinclude

SRCDIR   = src
SOURCES  = $(SRCDIR)/main.cpp \
           $(SRCDIR)/math_utils.cpp \
           $(SRCDIR)/shapes.cpp \
           $(SRCDIR)/event_system.cpp \
           $(SRCDIR)/logger.cpp \
           $(SRCDIR)/plugin_a.cpp \
           $(SRCDIR)/plugin_b.cpp

OBJECTS  = $(SOURCES:.cpp=.o)
TARGET   = benchmark_multi_tu

# ── Default: build ────────────────────────────────────────────────────────────
all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJECTS)

$(SRCDIR)/%.o: $(SRCDIR)/%.cpp
	$(CXX) $(CXXFLAGS) $(INCLUDES) -c $< -o $@

# ── Build with sanitizers ────────────────────────────────────────────────────
san: CXXFLAGS += -fsanitize=address,undefined
san: clean all

# ── Run ──────────────────────────────────────────────────────────────────────
run: $(TARGET)
	./$(TARGET)

# ── Emit LLVM IR per TU (useful for IR-based tools) ─────────────────────────
ir:
	@mkdir -p ir_output
	@for src in $(SOURCES); do \
		base=$$(basename $$src .cpp); \
		$(CXX) $(CXXFLAGS) $(INCLUDES) -S -emit-llvm -o ir_output/$$base.ll $$src; \
		echo "  $$src → ir_output/$$base.ll"; \
	done

# ── Clean ────────────────────────────────────────────────────────────────────
clean:
	rm -f $(TARGET) $(OBJECTS)
	rm -rf ir_output

.PHONY: all san run ir clean
