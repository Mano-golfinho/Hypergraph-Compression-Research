PCC = g++
PCFLAGS = -std=c++14 -I../../include -fopenmp -O3 -march=native -DNDEBUG

# OneDimArray versions
ONEDIM = BFSDirOneDimArray PRDirOneDimArray SCCDirOneDimArray

# AdjList versions
ADJLIST = BFSDirAdjList PRDirAdjList SCCDirAdjList

ALL = $(ONEDIM) $(ADJLIST)

all: $(ALL)

% : %.cpp
	$(PCC) $(PCFLAGS) -o $@ $<

clean :
	rm -f *.o $(ALL) *.exe

cleansrc :
	rm -f *.o $(ALL) *.exe

