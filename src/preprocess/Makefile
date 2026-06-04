PCC = g++
PCFLAGS = -std=c++14 -fopenmp -O3 -march=native -DNDEBUG -I../../include

ALL = compressDirUnordering reorderDirVertices reorderDirHyperedges reorderDirBoth

all: $(ALL)

% : %.cpp
	$(PCC) $(PCFLAGS) -o $@ $<

clean :
	rm -f *.o $(ALL) *.exe

cleansrc :
	rm -f *.o $(ALL) *.exe

