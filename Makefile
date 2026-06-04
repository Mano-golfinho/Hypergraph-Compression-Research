# Root Makefile for Directed Hypergraph Project

SUBDIRS = src/apps src/preprocess src/memory_measure

.PHONY: all clean cleansrc $(SUBDIRS)

all: $(SUBDIRS)

$(SUBDIRS):
	$(MAKE) -C $@

clean:
	@for dir in $(SUBDIRS); do \
		echo "Cleaning $$dir..."; \
		$(MAKE) -C $$dir clean; \
	done

cleansrc:
	@for dir in $(SUBDIRS); do \
		echo "Cleaning $$dir (src)..."; \
		$(MAKE) -C $$dir cleansrc; \
	done
