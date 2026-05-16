CXX ?= g++
MPICXX ?= mpicxx
ISPC ?= ispc

CXXFLAGS ?= -O2 -std=c++17 -Wall -Wextra -pedantic
LDFLAGS ?=

BUILD_DIR := build
COMMON_SRC := impls/common/kernels.cpp impls/common/main.cpp
COMMON_INC := -Iimpls/common

.PHONY: all clean test bench profile mpi ispc

all: $(BUILD_DIR)/serial $(BUILD_DIR)/openmp mpi ispc

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR) results/raw results/figures

$(BUILD_DIR)/serial: $(COMMON_SRC) impls/common/kernels.h | $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(COMMON_INC) -DIMPLEMENTATION_NAME=\"serial\" $(COMMON_SRC) -o $@ $(LDFLAGS)

$(BUILD_DIR)/openmp: $(COMMON_SRC) impls/common/kernels.h | $(BUILD_DIR)
	@if printf 'int main(){return 0;}\n' | $(CXX) -x c++ -fopenmp -o /tmp/openmp-check-$$$$ - >/dev/null 2>&1; then \
		rm -f /tmp/openmp-check-$$$$; \
		$(CXX) $(CXXFLAGS) $(COMMON_INC) -DIMPLEMENTATION_NAME=\"openmp\" -DENABLE_OPENMP $(COMMON_SRC) -fopenmp -o $@ $(LDFLAGS); \
	else \
		echo "OpenMP unsupported by $(CXX); building compatibility binary without OpenMP runtime"; \
		$(CXX) $(CXXFLAGS) $(COMMON_INC) -DIMPLEMENTATION_NAME=\"openmp\" $(COMMON_SRC) -o $@ $(LDFLAGS); \
	fi

mpi: $(BUILD_DIR)
	@if command -v $(MPICXX) >/dev/null 2>&1; then \
		$(MPICXX) $(CXXFLAGS) $(COMMON_INC) impls/mpi/mpi_main.cpp -o $(BUILD_DIR)/mpi ; \
	else \
		echo "mpicxx not found; skipping MPI binary"; \
	fi

ispc: $(BUILD_DIR)
	@if command -v $(ISPC) >/dev/null 2>&1; then \
		$(ISPC) impls/ispc/kernels.ispc -O2 --target=host --arch=x86-64 -h $(BUILD_DIR)/kernels_ispc.h -o $(BUILD_DIR)/kernels_ispc.o && \
		$(CXX) $(CXXFLAGS) -I$(BUILD_DIR) impls/ispc/ispc_driver.cpp $(BUILD_DIR)/kernels_ispc.o -o $(BUILD_DIR)/ispc ; \
	else \
		echo "ispc not found; skipping ISPC binary"; \
	fi

test: $(BUILD_DIR)/serial $(BUILD_DIR)/openmp
	python3 tests/compare_kernels.py

bench: all
	bash bench/run_all.sh

profile: $(BUILD_DIR)/serial
	bash bench/profile.sh

clean:
	rm -rf $(BUILD_DIR)
