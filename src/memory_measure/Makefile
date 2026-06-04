PCC = g++
PCFLAGS = -std=c++14 -I../../include -fopenmp -O3 -march=native -DNDEBUG

ALL = measureDirMemory

all: $(ALL)

% : %.cpp
	$(PCC) $(PCFLAGS) -o $@ $<

clean :
	rm -f *.o $(ALL) *.exe

cleansrc :
	rm -f *.o $(ALL) *.exe

