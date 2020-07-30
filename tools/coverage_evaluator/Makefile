main: main.o libreprl.o coverage.o
	g++ -g -o main *.o -lrt
main.o:
	g++ -g -c main.cc --std=c++17
coverage.o: libcoverage.h
	gcc -g -c coverage.c
libreprl.o: libreprl.h
	gcc -g -c libreprl.c


.PHONY: clean
clean:
	rm main *.o

