#include "tree_sitter/alloc.h"
#include "tree_sitter/parser.h"
#include "tree_sitter/array.h"

#ifdef DEBUG
#define DEBUG(...) printf(__VA_ARGS__)
#else
#define DEBUG(...)
#endif

enum TokenType {
    OPEN_PAREN, OPEN_BRACE, CLOSE,
    RAW_START, RAW_CONTENT, RAW_END,
    ERROR_SENTINEL
};

typedef struct {
    uint8_t indent;
    uint8_t n_unclosed;
} Level;

typedef enum {
    NOT_IN_RAW,
    STARTED_RAW,
    FINISHED_RAW,
} RawState;

typedef struct {
    Array(Level) levels;
    bool closing;
    uint8_t closing_indent;
    RawState raw_state;
    uint8_t n_hashes;
} Scanner;

bool tree_sitter_airy_external_scanner_scan(
    void *payload,
    TSLexer *lexer,
    const bool *valid_symbols
) {
    if (valid_symbols[ERROR_SENTINEL]) {
        return false;
    }

    Scanner *scanner = (Scanner *)payload;

    if (scanner->raw_state == STARTED_RAW) {
        for (;;) {
            if (lexer->lookahead == ']') {
                lexer->mark_end(lexer);
                lexer->advance(lexer, false);

                uint8_t n_hashes = 0;
                while (lexer->lookahead == '#') {
                    lexer->advance(lexer, false);
                    n_hashes++;
                }

                if (n_hashes >= scanner->n_hashes) {
                    break;
                }
            }
            else if (lexer->lookahead == '\n') {
                lexer->mark_end(lexer);
                break;
            }
            else if (lexer->lookahead == '\r') {
                lexer->mark_end(lexer);
                lexer->advance(lexer, false);
                if (lexer->lookahead == '\n') {
                    break;
                }
            }
            else {
                lexer->advance(lexer, false);
            }
        }
        scanner->raw_state = FINISHED_RAW;
        lexer->result_symbol = RAW_CONTENT;
        return true;
    }
    else if (scanner->raw_state == FINISHED_RAW) {
        if (lexer->lookahead == ']') {
            lexer->advance(lexer, false);
            while (lexer->lookahead == '#') {
                lexer->advance(lexer, false);
            }
            scanner->raw_state = NOT_IN_RAW;
            lexer->result_symbol = RAW_END;
            return true;
        }
        else if (lexer->lookahead == '\n' || lexer->lookahead == '\r') {
            scanner->raw_state = NOT_IN_RAW;
            lexer->result_symbol = RAW_END;
            return true;
        }
        else {
            assert(false);
        }
    }

    bool new_line = false;
    uint8_t indent = 0;

    for (;;) {
        if (lexer->lookahead == '\n') {
            lexer->advance(lexer, true);
            new_line = true;
            indent = 0;
        }
        else if (lexer->lookahead == ' ' || lexer->lookahead == '\t') {
            lexer->advance(lexer, true);
            indent++;
        }
        else if (lexer->lookahead == '\r' || lexer->lookahead == '\f') {
            lexer->advance(lexer, true);
        }
        else if (lexer->eof(lexer)) {
            new_line = true;
            indent = 0;
            break;
        }
        else {
            break;
        }
    }

    if (new_line) {
        uint8_t last_indent = array_back(&scanner->levels)->indent;
        if (indent > last_indent) {
            Level level = {
                .n_unclosed = 0,
                .indent = indent,
            };
            array_push(&scanner->levels, level);
            DEBUG("new level at %d\n", level.indent);
        } else {
            scanner->closing = true;
            scanner->closing_indent = indent;
        }
    }

    while (scanner->closing) {
        Level *last_level = array_back(&scanner->levels);
        if (last_level->n_unclosed > 0) {
            DEBUG("close %dth at %d\n", last_level->n_unclosed, last_level->indent);
            last_level->n_unclosed--;
            lexer->result_symbol = CLOSE;
            return true;
        } else {
            if (scanner->levels.size >= 2) {
                array_pop(&scanner->levels);
                uint8_t new_last_indent = array_back(&scanner->levels)->indent;
                if (scanner->closing_indent > new_last_indent) {
                    scanner->closing = false;
                    Level level = {
                        .n_unclosed = 0,
                        .indent = scanner->closing_indent,
                    };
                    array_push(&scanner->levels, level);
                    DEBUG("new level at %d\n", scanner->closing_indent);
                }
            } else {
                scanner->closing = false;
            }
        }
    }

    if (lexer->lookahead == '(' || lexer->lookahead == '{') {
        lexer->advance(lexer, false);
        array_back(&scanner->levels)->n_unclosed++;
        if (lexer->lookahead == '(') { lexer->result_symbol = OPEN_PAREN; }
        else { lexer->result_symbol = OPEN_BRACE; }
        DEBUG("open at %d\n", array_back(&scanner->levels)->indent);
        return true;
    }
    else if (lexer->lookahead == ')' || lexer->lookahead == '}') {
        lexer->advance(lexer, false);
        Level *last_level = array_back(&scanner->levels);
        if (last_level->n_unclosed > 0) {
            last_level->n_unclosed--;
            lexer->result_symbol = CLOSE;
            DEBUG("close %dth at %d\n", last_level->n_unclosed, last_level->indent);
            return true;
        }
    }
    else if (lexer->lookahead == '[' || lexer->lookahead == '#') {
        lexer->mark_end(lexer);
        scanner->n_hashes = 0;
        while (lexer->lookahead == '#') {
            lexer->advance(lexer, false);
            scanner->n_hashes++;
        }
        if (lexer->lookahead != '[') {
            return false;
        }
        lexer->advance(lexer, false);
        lexer->mark_end(lexer);

        scanner->raw_state = STARTED_RAW;

        lexer->result_symbol = RAW_START;
        return true;
    }

    return false;
}

unsigned tree_sitter_airy_external_scanner_serialize(
    void *payload,
    char *buffer
) {
    Scanner *scanner = (Scanner *)payload;
    unsigned size = 0;

    buffer[size++] = (char)(scanner->levels.size & 0xFF);

    for (uint32_t i = 0; i < scanner->levels.size; i++) {
        Level *level = array_get(&scanner->levels, i);
        buffer[size++] = (char)level->indent;
        buffer[size++] = (char)level->n_unclosed;
    }

    buffer[size++] = (char)scanner->closing;
    buffer[size++] = (char)scanner->closing_indent;
    buffer[size++] = (char)scanner->raw_state;
    buffer[size++] = (char)scanner->n_hashes;

    return size;
}

void tree_sitter_airy_external_scanner_deserialize(
    void *payload,
    const char *buffer,
    unsigned length
) {
    if (length > 0) {
        Scanner *scanner = (Scanner *)payload;
        unsigned size = 0;

        array_delete(&scanner->levels);

        uint8_t levels_size = buffer[size++];
        array_reserve(&scanner->levels, levels_size);

        for (uint32_t i = 0; i < levels_size; i++) {
            Level level = {
                .indent = (uint8_t)buffer[size++],
                .n_unclosed = (uint8_t)buffer[size++],
            };
            array_push(&scanner->levels, level);
        }

        scanner->closing = (bool)buffer[size++];
        scanner->closing_indent = (uint8_t)buffer[size++];
        scanner->raw_state = (RawState)buffer[size++];
        scanner->n_hashes = (uint8_t)buffer[size++];

        assert(size == length);
    }
}

void *tree_sitter_airy_external_scanner_create() {
    Scanner *scanner = ts_calloc(1, sizeof(Scanner));

    array_init(&scanner->levels);
    Level level = { .indent = 0, .n_unclosed = 0 };
    array_push(&scanner->levels, level);

    scanner->raw_state = NOT_IN_RAW;

    return scanner;
}

void tree_sitter_airy_external_scanner_destroy(void *payload) {
    Scanner *scanner = (Scanner *)payload;
    array_delete(&scanner->levels);
    ts_free(scanner);
}
