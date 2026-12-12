# Parallel Digital Logic Simulator

C++17, CMake and standard threads. Build with `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release` and `cmake --build build`. Run `ctest --test-dir build --output-on-failure`, `./build/eda_tool` to generate simulation.vcd, or `./build/eda_tool --benchmark` for CSV serial/parallel timings of 10,000 gates across 100 input timestamps.

The event priority queue orders by time and insertion sequence. Events at a timestamp are applied before combinational settling. A dependency graph rejects multiple drivers and combinational cycles; topological levels partition independent gates. Four asynchronous workers evaluate wide levels with a barrier before publishing results. DFFs sample on known 0-to-1 edges. Four-state inputs are supported, with Z treated as unknown by logic gates. VCD output can be opened in the waveform viewer.

Tests cover logic cases, deterministic serial/parallel trace equality, DFF sampling and cycle rejection. This is a zero-delay educational simulator, not a Verilog-compliant simulator. It reevaluates all combinational levels at each timestamp, has no persistent thread pool, resolved multi-driver nets, HDL parser, or full sequential delta-cycle semantics. Benchmark includes setup and history storage; parallel speedup is not guaranteed.
