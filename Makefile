# Makefile - one-command build for the CSEN 79 order book project.
#
#   make          build the app, the unit tests, and the workload generators
#   make test     build, then run every unit test
#   make sample   build, then check the app against samples/p1_demo (no output from diff = pass)
#   make asan     build with AddressSanitizer + UBSan, then run the tests and the sample under it
#   make fast     build with counters compiled out (for pure timings)
#   make clean    delete every build folder

.PHONY: all test sample asan fast clean workloads bench clean-workloads bench-dll bench-dll-fast bench-vector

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
	rm -rf build build-asan build-fast

workloads: all
	sh bench/make_workloads.sh

bench: workloads
	sh bench/run_bench.sh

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
