CXX      = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O0 -g
TARGET   = benchmark
SRC      = call_graph_benchmark.cpp

# ── Default: build ────────────────────────────────────────────────────────────
all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(SRC)

# ── Build with sanitizers (catches UB and memory errors at runtime) ───────────
san:
	$(CXX) $(CXXFLAGS) -fsanitize=address,undefined -o $(TARGET)_san $(SRC)

# ── Run the benchmark ─────────────────────────────────────────────────────────
run: $(TARGET)
	./$(TARGET)

# ── Emit LLVM IR (useful for tools that analyse IR instead of source) ─────────
ir: $(SRC)
	$(CXX) $(CXXFLAGS) -S -emit-llvm -o $(TARGET).ll $(SRC)

# ── Emit assembly (helps verify O0 kept all calls intact) ─────────────────────
asm: $(SRC)
	$(CXX) $(CXXFLAGS) -S -o $(TARGET).s $(SRC)

# ── Clean ─────────────────────────────────────────────────────────────────────
clean:
	rm -f $(TARGET) $(TARGET)_san $(TARGET).ll $(TARGET).s

.PHONY: all san run ir asm clean
