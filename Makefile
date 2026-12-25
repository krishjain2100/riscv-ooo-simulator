CXX = g++
CXXFLAGS = -std=c++17 -O3 -Wall -Wextra
CPPFLAGS = -Iinclude -Itests/include -MMD -MP
CLANG_FORMAT = clang-format

# Everything but main.cpp is shared with the fuzzer. Objects go to build/, in the same folders.
SRCS = $(filter-out src/main.cpp, $(shell find src -name '*.cpp'))
OBJS = $(SRCS:%.cpp=build/%.o)
MAIN_OBJ = build/src/main.o
FUZZ_OBJS = $(patsubst %.cpp, build/%.o, $(wildcard tests/fuzz/*.cpp))

# For `make programs`: any clang that supports riscv32, with lld
RISCV_CC = clang
RISCV_FLAGS = --target=riscv32-unknown-elf -march=rv32imf -mabi=ilp32f -mno-relax -O2 -fno-math-errno \
	-ffreestanding -nostdlib -fuse-ld=lld -Wl,-z,max-page-size=16,--strip-all -T programs/lib/link.ld
PROGRAMS = $(patsubst programs/%.c, programs/bin/%.elf, $(wildcard programs/*.c))

.PHONY: compile run test format programs experiments clean

compile:
	@$(MAKE) --no-print-directory -j4 main

# make run FILE=programs/bin/hello.elf
run: compile
	@./main "$(FILE)"

# Needs Python 3.9 or newer
test:
	@$(MAKE) --no-print-directory -j4 main build/fuzz
	@python3 tests/run.py

main: $(MAIN_OBJ) $(OBJS)
	@$(CXX) $^ -o $@

build/fuzz: $(FUZZ_OBJS) $(OBJS)
	@$(CXX) $^ -o $@

build/%.o: %.cpp Makefile
	@mkdir -p $(@D)
	@echo "Compiling $<"
	@$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

# The headers that each object depends on
-include $(MAIN_OBJ:.o=.d) $(OBJS:.o=.d) $(FUZZ_OBJS:.o=.d)

format:
	@find include src tests/include tests/fuzz -name '*.cpp' -o -name '*.h' | xargs $(CLANG_FORMAT) -i

programs: $(PROGRAMS)

programs/bin/%.elf: programs/%.c $(wildcard programs/lib/*)
	@mkdir -p programs/bin
	$(RISCV_CC) $(RISCV_FLAGS) programs/lib/start.s programs/lib/io.c $< -o $@

# Needs Python with matplotlib
experiments: compile
	@python3 experiments/run.py

clean:
	@rm -rf main build
