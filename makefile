MAKEFLAGS += --no-print-directory
.PHONY: clean cpp run bin

clean:
	@echo "cleaning old main:"
	-rm main

cpp: main.cpp
	@echo "compiling main.cpp:"
	clang++ main.cpp -O0 -o main -ferror-limit=0

run:
	@echo "running:"	
	@make cpp
	./main

bin: dev_tools/to_binary.py
	@echo "turning knowledge.bin into binary:\n"
	python dev_tools/to_binary.py
