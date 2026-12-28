UNAME_S := $(shell uname -s)

ifneq ($(wildcard ../aegis-core/mk/portable_openssl3.mk),)
  include ../aegis-core/mk/portable_openssl3.mk
else
  AEGIS_OPENSSL3_CFLAGS ?= $(shell \
    if [ -f /usr/include/openssl-3/openssl/opensslv.h ]; then echo "-I/usr/include/openssl-3"; \
    elif command -v pkg-config >/dev/null 2>&1 && pkg-config --exists openssl 2>/dev/null; then pkg-config --cflags openssl; \
    elif [ -d /opt/homebrew/opt/openssl@3/include ]; then echo "-I/opt/homebrew/opt/openssl@3/include"; \
    elif [ -d /usr/local/opt/openssl@3/include ]; then echo "-I/usr/local/opt/openssl@3/include"; \
    fi)
  AEGIS_OPENSSL3_LDFLAGS ?= $(shell \
    if [ -f /usr/lib/openssl-3/libcrypto.so ]; then echo "-L/usr/lib/openssl-3"; \
    elif command -v pkg-config >/dev/null 2>&1 && pkg-config --exists openssl 2>/dev/null; then pkg-config --libs-only-L openssl; \
    elif [ -d /opt/homebrew/opt/openssl@3/lib ]; then echo "-L/opt/homebrew/opt/openssl@3/lib"; \
    elif [ -d /usr/local/opt/openssl@3/lib ]; then echo "-L/usr/local/opt/openssl@3/lib"; \
    fi)
  AEGIS_PORTABLE_ABI_CFLAGS  ?= $(AEGIS_OPENSSL3_CFLAGS)
  ifeq ($(UNAME_S),Linux)
    AEGIS_PORTABLE_ABI_LDFLAGS ?= $(AEGIS_OPENSSL3_LDFLAGS) -static-libstdc++ -static-libgcc -Wl,--as-needed
  else
    AEGIS_PORTABLE_ABI_LDFLAGS ?= $(AEGIS_OPENSSL3_LDFLAGS)
  endif
  define AEGIS_VERIFY_PORTABLE_LINUX_ABI
	@true
  endef
endif

BINARY_NAME=bin/testudo-jmx
PLATFORM_BIN=bin/platforms/testudo-jmx-linux-amd64
ORACLE_BIN=build/testudo-jmx-arch30-oracle
JMH_ORACLE_BIN=build/testudo-jmh-arch30-oracle
GC_ORACLE_BIN=build/testudo-gc-safepoint-arch30-oracle
PORT_ORACLE_BIN=build/testudo-binary-port-arch30-oracle
PORT_ORACLE_O3_BIN=build/testudo-binary-port-arch30-oracle-o3
JMH_JAVA_DIR=bin/jmh-equiv
GC_JAVA_DIR=bin/gc-equiv
CXX ?= g++
ifeq ($(UNAME_S),Darwin)
  GC_SECTIONS_LDFLAGS := -Wl,-dead_strip
  STRIP_CMD := strip -x
else
  GC_SECTIONS_LDFLAGS := -Wl,--gc-sections
  STRIP_CMD := strip -s
endif
BIN_CXXFLAGS := -Os -ffunction-sections -fdata-sections -std=c++20 -Wall -Wextra -Werror $(AEGIS_PORTABLE_ABI_CFLAGS)
OBJDIR := obj
DEPFLAGS := -MMD -MP
CXXFLAGS := -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -std=c++20 -Wall -Wextra -Werror $(AEGIS_OPENSSL3_CFLAGS)
O3_ORACLE_CXXFLAGS := -O3 -std=c++20 -Wall -Wextra -Werror $(AEGIS_OPENSSL3_CFLAGS)

.PHONY: all build build-oracle prove test lint clean run cross-compile

all: build build-oracle test

$(OBJDIR)/testudo_jmx_native_cli.o: src/native/testudo_jmx_native_cli.cpp
	@mkdir -p $(OBJDIR)
	$(CXX) $(BIN_CXXFLAGS) $(DEPFLAGS) -c $< -o $@

$(BINARY_NAME): $(OBJDIR)/testudo_jmx_native_cli.o
	@mkdir -p bin bin/platforms
	$(CXX) $(BIN_CXXFLAGS) $< -o $@ $(AEGIS_PORTABLE_ABI_LDFLAGS) $(GC_SECTIONS_LDFLAGS) -lcrypto -lpthread
	$(STRIP_CMD) $@
	chmod 755 $@
	$(call AEGIS_VERIFY_PORTABLE_LINUX_ABI,$@)
	@cp $(BINARY_NAME) $(PLATFORM_BIN)

build: $(BINARY_NAME)
	@mkdir -p $(JMH_JAVA_DIR) $(GC_JAVA_DIR)
	@if command -v javac >/dev/null 2>&1; then \
		javac -d $(JMH_JAVA_DIR) bench/jmh/JMeterVariablesJmhEquivalenceBench.java && \
		javac -d $(GC_JAVA_DIR) bench/gc/JMeterGcSafepointBreakingPointSim.java; \
	fi

-include $(wildcard $(OBJDIR)/*.d)

cross-compile: build

build-oracle: build
	@mkdir -p build
	$(CXX) $(CXXFLAGS) test/testudo_jmx_arch30_oracle.cpp -o $(ORACLE_BIN) $(AEGIS_OPENSSL3_LDFLAGS) -lcrypto -lpthread
	$(CXX) $(CXXFLAGS) test/testudo_jmh_arch30_oracle.cpp -o $(JMH_ORACLE_BIN) $(AEGIS_OPENSSL3_LDFLAGS) -lcrypto -lpthread
	$(CXX) $(CXXFLAGS) test/testudo_gc_safepoint_arch30_oracle.cpp -o $(GC_ORACLE_BIN) $(AEGIS_OPENSSL3_LDFLAGS) -lcrypto -lpthread
	$(CXX) $(CXXFLAGS) test/testudo_binary_port_arch30_oracle.cpp -o $(PORT_ORACLE_BIN) $(AEGIS_OPENSSL3_LDFLAGS) -lcrypto -lpthread
	$(CXX) $(O3_ORACLE_CXXFLAGS) test/testudo_binary_port_arch30_oracle.cpp -o $(PORT_ORACLE_O3_BIN) $(AEGIS_OPENSSL3_LDFLAGS) -lcrypto -lpthread

prove:
	../aegis-core/bin/aegisc prove src/aegis/testudo_jmx_binary_execution_kernel.aeg --no-cache
	../aegis-core/bin/aegisc prove src/aegis/testudo_jmeter_component_stress_gate_kernel.aeg --no-cache
	../aegis-core/bin/aegisc prove src/aegis/testudo_jmh_microbench_gate_kernel.aeg --no-cache
	../aegis-core/bin/aegisc prove src/aegis/testudo_gc_safepoint_gate_kernel.aeg --no-cache

test: build build-oracle
	./$(PORT_ORACLE_BIN) --self-test-mutants
	./$(PORT_ORACLE_BIN)
	./$(PORT_ORACLE_O3_BIN) --self-test-mutants
	./$(PORT_ORACLE_O3_BIN)
	./$(ORACLE_BIN) --self-test-mutants
	./$(ORACLE_BIN)
	./$(JMH_ORACLE_BIN) --self-test-mutants
	./$(JMH_ORACLE_BIN)
	./$(GC_ORACLE_BIN) --self-test-mutants
	./$(GC_ORACLE_BIN)

lint:
	$(CXX) -fsyntax-only -std=c++20 -Wall -Wextra -Werror src/native/testudo_jmx_native_cli.cpp

clean:
	rm -rf $(OBJDIR) bin/testudo-jmx bin/testudo-jmx.exe $(ORACLE_BIN) $(JMH_ORACLE_BIN) $(GC_ORACLE_BIN) $(PORT_ORACLE_BIN) $(PORT_ORACLE_O3_BIN) $(JMH_JAVA_DIR) $(GC_JAVA_DIR) bin/platforms bin/.oracle_tmp_* bin/.tbin_tmp_* dist/

run: build
	./$(BINARY_NAME) --help
