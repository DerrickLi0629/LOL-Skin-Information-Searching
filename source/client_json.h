#ifndef LOL_CLIENT_JSON_H
#define LOL_CLIENT_JSON_H
#include <ctype.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "classic_skins.h"

typedef struct {
    size_t first, last, next;
    char type;
} JsonToken;

typedef struct {
    const char *input;
    size_t pos, used, capacity;
    JsonToken *tokens;
} Json;

static void jsonSpace(Json *j) {
    while (j->input[j->pos] && strchr(" \t\r\n", j->input[j->pos])) j->pos++;
}

static int jsonValue(Json *j, unsigned depth) {
    jsonSpace(j);
    if (depth > 32 || j->used == j->capacity) return 0;
    JsonToken *t = &j->tokens[j->used++];
    t->first = j->pos;
    t->type = j->input[j->pos];
    if (t->type == '{' || t->type == '[') {
        char close = t->type == '{' ? '}' : ']';
        j->pos++;
        jsonSpace(j);
        if (j->input[j->pos] != close) {
            for (;;) {
                if (t->type == '{') {
                    if (j->input[j->pos] != '"' || !jsonValue(j, depth + 1)) return 0;
                    jsonSpace(j);
                    if (j->input[j->pos++] != ':') return 0;
                }
                if (!jsonValue(j, depth + 1)) return 0;
                jsonSpace(j);
                if (j->input[j->pos] == close) break;
                if (j->input[j->pos++] != ',') return 0;
                jsonSpace(j);
            }
        }
        j->pos++;
    } else if (t->type == '"') {
        j->pos++;
        while (j->input[j->pos] != '"') {
            unsigned char c = j->input[j->pos++];
            if (c < 32) return 0;
            if (c == '\\') {
                c = j->input[j->pos++];
                if (!c || !strchr("\"\\/bfnrtu", c)) return 0;
                if (c == 'u') {
                    for (int k = 0; k < 4; k++)
                        if (!isxdigit((unsigned char)j->input[j->pos++])) return 0;
                }
            }
        }
        j->pos++;
    } else {
        const char *literal = t->type == 't' ? "true" : t->type == 'f' ? "false" : "null";
        if (t->type == 't' || t->type == 'f' || t->type == 'n') {
            size_t n = strlen(literal);
            if (strncmp(j->input + j->pos, literal, n)) return 0;
            j->pos += n;
        } else {
            if (j->input[j->pos] == '-') j->pos++;
            if (j->input[j->pos] == '0') j->pos++;
            else {
                if (!isdigit((unsigned char)j->input[j->pos])) return 0;
                while (isdigit((unsigned char)j->input[j->pos])) j->pos++;
            }
            if (j->input[j->pos] == '.') {
                j->pos++;
                if (!isdigit((unsigned char)j->input[j->pos])) return 0;
                while (isdigit((unsigned char)j->input[j->pos])) j->pos++;
            }
            if (j->input[j->pos] == 'e' || j->input[j->pos] == 'E') {
                j->pos++;
                if (j->input[j->pos] == '+' || j->input[j->pos] == '-') j->pos++;
                if (!isdigit((unsigned char)j->input[j->pos])) return 0;
                while (isdigit((unsigned char)j->input[j->pos])) j->pos++;
            }
        }
    }
    t->last = j->pos;
    t->next = j->used;
    return 1;
}

static int jsonParse(Json *j, const char *input) {
    *j = (Json){.input = input, .capacity = strlen(input) / 2 + 2};
    j->tokens = calloc(j->capacity, sizeof(*j->tokens));
    if (!j->tokens) return 0;
    if (!jsonValue(j, 0)) return 0;
    jsonSpace(j);
    return !input[j->pos];
}

static const JsonToken *jsonField(const Json *j, const JsonToken *object, const char *key) {
    if (!object || object->type != '{') return NULL;
    size_t length = strlen(key);
    for (size_t i = (size_t)(object - j->tokens) + 1; i < object->next; i = j->tokens[i + 1].next) {
        const JsonToken *name = &j->tokens[i];
        if (name->last - name->first == length + 2 &&
            !memcmp(j->input + name->first + 1, key, length)) return name + 1;
    }
    return NULL;
}

static uint64_t jsonUnsigned(const Json *j, const JsonToken *t) {
    if (!t) return 0;
    size_t first = t->first, last = t->last;
    if (t->type == '"') { first++; last--; }
    uint64_t number = 0;
    for (; first < last; first++) {
        unsigned digit = (unsigned)(j->input[first] - '0');
        if (digit > 9 || number > (UINT64_MAX - digit) / 10) return 0;
        number = number * 10 + digit;
    }
    return number;
}

static int jsonOwnedSkin(const Json *j, const JsonToken *t, unsigned *id) {
    uint64_t n = jsonUnsigned(j, jsonField(j, t, "id"));
    if (!n || n > UINT32_MAX) return 0;
    if (isClassicModeSkin((unsigned)n)) {
        *id = 0;
        return 1;
    }
    const JsonToken *ownership = jsonField(j, t, "ownership");
    const JsonToken *owned = jsonField(j, ownership, "owned");
    const JsonToken *rental = jsonField(j, ownership, "rental");
    const JsonToken *rented = jsonField(j, rental, "rented");
    const JsonToken *base = jsonField(j, t, "isBase");
    if (!owned || (owned->type != 't' && owned->type != 'f')) return 0;
    *id = (owned->type == 't' && !(base && base->type == 't') &&
           !(rented && rented->type == 't') && n % 1000) ? (unsigned)n : 0;
    return 1;
}
#endif
