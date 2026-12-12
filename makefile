SRC = src/main.c src/ui.c
CFLAGS = -Wall -Wextra 
.PHONY: debug test clean release

debug:
	gcc $(SRC) -g -fsanitize=address,undefined $(CFLAGS) -o main -lm -lraylib
clean:
	rm -f main
release: 
	gcc $(SRC) -O2 $(CFLAGS) -o main -lm -lraylib 
test: debug
	./run_tests.sh
