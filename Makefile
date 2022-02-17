.DEFAULT_GOAL := libfaas

CC=g++
CFLAGS=-std=c++14 -g -Wall -O0 -I./include 

SRC=./src
INC=./include
BUILD=./build
LIB=./lib

$(LIB):
	mkdir -p $(LIB)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: $(SRC)/%.cpp $(INC)/%.h | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

libfaas: $(BUILD)/faas_module.o $(BUILD)/trace.o $(BUILD)/recorder.o | $(LIB)
	ar rcs $(LIB)/libfaas.a $^

clean:
	rm -f $(BUILD)/*.o $(LIB)/libfaas.a
