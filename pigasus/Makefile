.DEFAULT_GOAL := all

CC=g++

LIB=../lib
INC=../include
BUILD=./build
SRC=./src

CFLAGS=-std=c++17 -O3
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

clean:
	rm -f $(BUILD)/*

all: \
$(BUILD)/pigasus_fifo \
$(BUILD)/test_fifo \
$(BUILD)/pigasus_flit_fifo \
$(BUILD)/pigasus_server_opt \
$(BUILD)/pigasus_server_opt_pt0 \
$(BUILD)/pigasus_fifo_opt \
$(BUILD)/rapidd_pt0 \
$(BUILD)/type1_pt0 \
$(BUILD)/paper_example \
$(BUILD)/paper_example_old \
$(BUILD)/3d_rendering \
$(BUILD)/pigasus_fccm \
$(BUILD)/pigasus_fccm_flit
