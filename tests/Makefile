.DEFAULT_GOAL := all

CC=g++

LIB=../lib
INC=../include
BUILD=./build
SRC=./src

CFLAGS=-std=c++17 -O3 -g
WFLAGS=-Wall
LDFLAGS=-I../include -L../lib -L/usr/local/lib -Wl,-rpath,/usr/local/lib
LDLIBS= -lrapidq -lsystemc -lcgraph -lgvc

DEPS:=$(INC)/rapidq_module.h \
	  $(INC)/trace.h \
	  $(INC)/property.h \
	  $(INC)/recorder.h \
	  $(LIB)/librapidq.a

$(LIB)/librapidq.a:
	make -C ..

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%: $(SRC)/%.cpp $(DEPS) | $(BUILD)
	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

# $(BUILD)/source_sink: $(SRC)/source_sink.cpp $(DEPS)
# 	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

# $(BUILD)/fifo_test: $(SRC)/fifo_test.cpp $(DEPS)
# 	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

# $(BUILD)/fifo_mm_test: $(SRC)/fifo_mm_test.cpp $(DEPS)
# 	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

# $(BUILD)/server_test: $(SRC)/server_test.cpp $(DEPS)
# 	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

# $(BUILD)/parallel_server_test: $(SRC)/parallel_server_test.cpp $(DEPS)
# 	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

# $(BUILD)/merge_test: $(SRC)/merge_test.cpp $(DEPS)
# 	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

# $(BUILD)/nfpm: $(SRC)/nfpm.cpp $(DEPS)
# 	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

# $(BUILD)/fast-slow_path: $(SRC)/fast-slow_path.cpp $(DEPS)
# 	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

# $(BUILD)/pigasus_arch_simple: $(SRC)/pigasus_arch_simple.cpp $(DEPS)
# 	$(CC) $(CFLAGS) $(WFLAGS) $(LDFLAGS) $< $(LDLIBS) -o $@

clean:
	rm -f $(BUILD)/*

test: all
	python3 ./run_tests.py

all: $(BUILD)/clocked_source_sink \
	 $(BUILD)/source_sink \
	 $(BUILD)/fifo_test \
	 $(BUILD)/fifo_mm_test \
	 $(BUILD)/fifo_trace_test \
	 $(BUILD)/on_off_test \
	 $(BUILD)/nfpm \
	 $(BUILD)/fast-slow_path \
	 $(BUILD)/bursty_fast-slow_path \
	 $(BUILD)/server_test \
	 $(BUILD)/pipelined_server_test \
	 $(BUILD)/server_trace_test \
	 $(BUILD)/closed_system_test \
	 $(BUILD)/parallel_server_test \
	 $(BUILD)/merge_test \
	 $(BUILD)/route_modifier_test \
	 $(BUILD)/router_test \
	 $(BUILD)/pigasus_arch_simple \
	 $(BUILD)/double_ring_test \
	 $(BUILD)/mesh_2d_test \
	 $(BUILD)/mesh_placement_linear \
	 $(BUILD)/fusion_server_test \
	 $(BUILD)/replicate_test \
	 $(BUILD)/mvm \
	 $(BUILD)/mvm_multitenant \
	 $(BUILD)/overflow_trace_test \
	 $(BUILD)/overflow_flit_test \
	 $(BUILD)/unit_recorder_test \
	 $(BUILD)/unit_fifo_trace_test \
	 $(BUILD)/unit_routing_server_test
