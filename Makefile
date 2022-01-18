CC=g++
CFLAGS=-std=c++14 -g -Wall -O0

%.o: %.cpp %.h
	$(CC) $(CFLAGS) -c $<

libfaas: faas_module.o trace.o
	ar rcs libfaas.a $^

clean:
	rm -f *.o libfaas.a
