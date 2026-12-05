CC := gcc
CFLAGS := -Wall -Wextra -g -O2

compiled/lexer.o: libs/lexer/lexer.c libs/lexer/lexer.h
	$(CC) $(CFLAGS) -c $< -o $@

compiled/lexerDebug.o: libs/lexer/lexerDebug.c libs/lexer/lexerDebug.h
	$(CC) $(CFLAGS) -c $< -o $@

compiled/main.o: main.c libs/includes.h
	$(CC) $(CFLAGS) -c $< -o $@

compiled/hashmap.o: libs/utils/hashmap.c libs/utils/hashmap.h
	$(CC) $(CFLAGS) -c $< -o $@

compiled/strtod.o: libs/utils/strtod.c libs/utils/strtod.h
	$(CC) $(CFLAGS) -c $< -o $@

compiled/debug-tree.o: libs/utils/debug-tree.c libs/utils/debug-tree.h
	$(CC) $(CFLAGS) -c $< -o $@

compiled/parser.o: libs/parser/parser.c libs/parser/parser.h
	$(CC) $(CFLAGS) -c $< -o $@

compiled/parserDebug.o: libs/parser/parserDebug.c libs/parser/parserDebug.h
	$(CC) $(CFLAGS) -c $< -o $@

compiled/pratt.o: libs/parser/pratt.c libs/parser/pratt.h
	$(CC) $(CFLAGS) -c $< -o $@

app: compiled/lexer.o compiled/lexerDebug.o compiled/main.o compiled/hashmap.o compiled/parser.o compiled/parserDebug.o compiled/pratt.o compiled/debug-tree.o compiled/strtod.o
	$(CC) $^ -o $@

clean:
	rm -rf ./compiled/*
	rm app

runscript: app
	clear && echo "" && echo "" && echo "" && ./app ./script.hasan && echo "" && echo "" && echo ""
