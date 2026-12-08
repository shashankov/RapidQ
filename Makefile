CC=g++
CFLAGS=-std=c++17 -Wall -O3 -I./include -DRAPIDQ_PLOT_SCRIPTS_DIR=\"$(abspath $(SRC)/plot_scripts)\"

SRC=./src
INC=./include
BUILD=./build
LIB=./lib

DEPS=$(BUILD)/distribution/rapidq_distribution_base.o \
	 $(BUILD)/distribution/rapidq_exponential.o \
	 $(BUILD)/distribution/rapidq_on_off.o \
	 $(BUILD)/distribution/rapidq_constant.o \
	 $(BUILD)/rapidq.o \
	 $(BUILD)/rapidq_module.o \
	 $(BUILD)/trace.o \
	 $(BUILD)/recorder.o \
	 $(BUILD)/source.o \
	 $(BUILD)/source_mm.o \
	 $(BUILD)/source_trace.o \
	 $(BUILD)/closed_sys_source.o \
	 $(BUILD)/clocked_source.o \
	 $(BUILD)/sink.o \
	 $(BUILD)/clocked_sink.o \
	 $(BUILD)/socket_monitor.o \
	 $(BUILD)/passthrough.o \
	 $(BUILD)/fork.o \
	 $(BUILD)/fork_overflow.o \
	 $(BUILD)/fork_rr.o \
	 $(BUILD)/fork_dd.o \
	 $(BUILD)/fork_burst.o \
	 $(BUILD)/fifo.o \
	 $(BUILD)/fifo_flit.o \
	 $(BUILD)/merge.o \
	 $(BUILD)/server.o \
	 $(BUILD)/server_flit.o \
	 $(BUILD)/pipelined_server.o \
	 $(BUILD)/parallel_server.o \
	 $(BUILD)/fusion_server.o \
	 $(BUILD)/replicate.o \
	 $(BUILD)/route_modifier.o \
	 $(BUILD)/route_modifier_rr.o \
	 $(BUILD)/stochastic_route_modifier.o \
	 $(BUILD)/noc_utils/crossbar.o \
	 $(BUILD)/noc_utils/routing_table.o \
	 $(BUILD)/noc_utils/router.o \
	 $(BUILD)/noc_utils/double_ring.o \
	 $(BUILD)/noc_utils/mesh_2d.o

.DEFAULT_GOAL := $(LIB)/librapidq.a

$(LIB):
	mkdir -p $(LIB)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/distribution:
	mkdir -p $(BUILD)/distribution

$(BUILD)/distribution/%.o: $(SRC)/distribution/%.cpp $(INC)/distribution/%.h | $(BUILD)/distribution
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/noc_utils:
	mkdir -p $(BUILD)/noc_utils

$(BUILD)/noc_utils/%.o: $(SRC)/noc_utils/%.cpp $(INC)/noc_utils/%.h | $(BUILD)/noc_utils
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: $(SRC)/%.cpp $(INC)/%.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(LIB)/librapidq.a: $(DEPS) | $(LIB)
	ar rcs $@ $^

clean:
	rm -rf $(BUILD) $(LIB)/librapidq.a

test: $(LIB)/librapidq.a
	$(MAKE) -j$(shell nproc) -C tests test

.PHONY: clean test
