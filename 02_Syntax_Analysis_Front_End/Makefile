CC ?= gcc
CFLAGS ?= -O2 -std=gnu11 -Wall -Wextra

TARGET := parser
GENERATED := generated_syntax_parser.c generated_syntax_parser.h generated_parser_lexer.c
RUNTIME_ARTIFACTS := $(TARGET) output.txt
EXTRA_GENERATED := sysy_syntax_parser.output

.PHONY: all regen clean distclean run

all: $(TARGET)

$(TARGET): generated_syntax_parser.c generated_parser_lexer.c
	$(CC) $(CFLAGS) -o $@ generated_syntax_parser.c generated_parser_lexer.c

generated_syntax_parser.c generated_syntax_parser.h: sysy_syntax_parser.bison
	bison -d -o generated_syntax_parser.c sysy_syntax_parser.bison

generated_parser_lexer.c: sysy_parser_lexer.flex generated_syntax_parser.h
	flex -o generated_parser_lexer.c sysy_parser_lexer.flex

regen: generated_syntax_parser.c generated_parser_lexer.c

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(RUNTIME_ARTIFACTS)

distclean: clean
	rm -f $(GENERATED) $(EXTRA_GENERATED)
