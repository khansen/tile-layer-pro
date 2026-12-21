CXX ?= c++
PYTHON ?= python3
CXXFLAGS ?= -O2

.PHONY: test sanitize clean

test:
	$(PYTHON) tests/prepare.py
	$(CXX) -std=c++17 -Wall -Wextra -Werror $(CXXFLAGS) -UNDEBUG tests/test.cpp -o build/test
	./build/test

sanitize:
	$(MAKE) test CXXFLAGS="-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer"

clean:
	rm -rf build
