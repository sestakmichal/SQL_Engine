.PHONY: test bench clean

test:
	cmake --preset debug
	cmake --build --preset debug
	ctest --preset debug

bench:
	cmake --preset release
	cmake --build --preset release
	./build/release/bench/bench_scan

clean:
	rm -rf build