# Makefile - one-command build for the CSEN 79 order book project.
#
#   make          build the app, the unit tests, and the workload generators
#   make test     build, then run every unit test
#   make sample   build, then check the app against samples/p1_demo (no output from diff = pass)
#   make asan     build with AddressSanitizer + UBSan, then run the tests and the sample under it
#   make fast     build with counters compiled out (for pure timings)
#   make clean    delete every build folder

# START of add: flag to swap leak-check platform(mac or linux)
UNAME_S := $(shell uname -s) #captures the os system when initialized
LEAK_STATE := .leak_mode
LEAK_OUT := results/bench_leak.txt
BENCH_MEM_ARGS ?= mem workloads/W1_10000.txt W1 main /tmp/bench_mem_leak.csv

ifeq ($(UNAME_S),Darwin)
LEAK_TOOL_MAC ?= leaks --atExit --
LEAK_TOOL_LINUX ?= valgrind --leak-check=full --show-leak-kinds=all
else
LEAK_TOOL_MAC ?= leaks --atExit --
LEAK_TOOL_LINUX ?= valgrind --leak-check=full --show-leak-kinds=all
endif
# END of add

.PHONY: all test sample asan fast clean workloads bench clean-workloads bench-dll bench-dll-fast bench-vector swap-leak-flags bench-leak plots

PYTHON ?= python3

all:
	cmake -S . -B build
	cmake --build build -j

test: all
	./build/tests

sample: all
	./build/app < samples/p1_demo.txt | grep -v "^STATS" | diff - samples/p1_demo.expected.txt
	@echo "sample: PASS (output matches samples/p1_demo.expected.txt)"

asan:
	cmake -S . -B build-asan -DSANITIZE=ON
	cmake --build build-asan -j
	./build-asan/tests
	if [ -x build-asan/app ]; then ./build-asan/app < samples/p1_demo.txt > /dev/null; fi
	@echo "asan: no errors reported"

fast:
	cmake -S . -B build-fast -DCOUNTERS=OFF
	cmake --build build-fast -j

clean:
	rm -rf build build-asan build-fast $(LEAK_STATE)
	#$(LEAK_STATE) added so that make clean resets the leak_state as well

workloads: all
	sh bench/make_workloads.sh

# Run W3 benchmarks directly to avoid stalling on W2 N=1,000,000 plain BST,
# appending W3 rows to m1_stats.csv and m2_replay.csv while keeping W1/W2 data.
bench: workloads
	@mkdir -p results
	for impl in main bst alt hash; do \
		./build/bench m1 workloads/W3_10000.txt W3 "$$impl" results/m1_stats.csv; \
	done
	for n in 1000 10000 100000 1000000; do \
		for impl in main bst alt hash; do \
			./build/bench time "workloads/W3_$${n}.txt" W3 "$$impl" results/m2_replay.csv; \
		done; \
	done

clean-workloads:
	sh bench/make_workloads.sh clean

bench-dll: all
	mkdir -p results
	./build/bench_dll_csv

bench-dll-fast: fast
	mkdir -p results
	./build-fast/bench_dll_csv

bench-vector: all
	mkdir -p results
	./build/bench_vector_csv

swap-leak-flags:
	@mkdir -p results
	@if [ -f "$(LEAK_STATE)" ] && [ "$$(cat $(LEAK_STATE))" = "linux" ]; then \
		echo "mac" > "$(LEAK_STATE)"; \
	else \
		echo "linux" > "$(LEAK_STATE)"; \
	fi
	@echo "Swapped leak check mode to: $$(cat $(LEAK_STATE))"

bench-leak: workloads
	@mkdir -p results
	@mode="$${LEAK_MODE:-$$(cat $(LEAK_STATE) 2>/dev/null || true)}"; \
	if [ -z "$$mode" ]; then \
		if [ "$(UNAME_S)" = "Darwin" ]; then mode="mac"; else mode="linux"; fi; \
	fi; \
	if [ "$$mode" = "mac" ]; then \
		echo "Running macOS leak check on ./build/bench..."; \
		$(LEAK_TOOL_MAC) ./build/bench $(BENCH_MEM_ARGS) > "$(LEAK_OUT)" 2>&1; \
	else \
		echo "Running Linux Valgrind leak check on ./build/bench..."; \
		$(LEAK_TOOL_LINUX) ./build/bench $(BENCH_MEM_ARGS) > "$(LEAK_OUT)" 2>&1; \
	fi; \
	cat "$(LEAK_OUT)"

plots:
	mkdir -p plots
	$(PYTHON) make_plots.py
