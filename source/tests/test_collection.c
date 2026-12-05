#include <assert.h>
#include <stdio.h>
#include "../client_json.h"

int main(void) {
    const char response[] =
        "[{\"id\":1000,\"isBase\":true,\"ownership\":{\"owned\":true}},"
        "{\"id\":1001,\"ownership\":{\"owned\":true,\"rental\":{\"rented\":false}}},"
        "{\"id\":1002,\"ownership\":{\"owned\":true,\"rental\":{\"rented\":true}}},"
        "{\"id\":1003,\"ownership\":{\"owned\":false}},"
        "{\"id\":\"518050\",\"ownership\":{\"owned\":true}},"
        "{\"id\":142045,\"ownership\":{\"owned\":true,\"future\":[null,-10.2e-2]}}]";
    const unsigned expected[] = {0, 1001, 0, 0, 518050, 142045};
    Json json;
    assert(jsonParse(&json, response));
    assert(json.tokens[0].type == '[');
    size_t count = 0;
    for (size_t i = 1; i < json.tokens[0].next; i = json.tokens[i].next) {
        unsigned id;
        assert(count < sizeof(expected) / sizeof(*expected));
        assert(jsonOwnedSkin(&json, &json.tokens[i], &id));
        assert(id == expected[count++]);
    }
    assert(count == sizeof(expected) / sizeof(*expected));
    free(json.tokens);

    /* Standard copies and independently valid skins remain in the collection. */
    const char *mixed[] = {
        "{\"id\":60019301,\"name\":\"经典 沃里克\",\"ownership\":{\"owned\":true}}",
        "{\"id\":60019302,\"ownership\":{\"owned\":true}}",
        "{\"id\":60099002}",
        "{\"id\":19004,\"ownership\":{\"owned\":true}}",
        "{\"id\":96065,\"name\":\"至臻 经典 克格莫男爵\",\"ownership\":{\"owned\":true}}",
    };
    const unsigned mixedExpected[] = {0, 0, 0, 19004, 96065};
    for (size_t i = 0; i < sizeof(mixedExpected) / sizeof(*mixedExpected); i++) {
        unsigned id;
        assert(jsonParse(&json, mixed[i]));
        assert(jsonOwnedSkin(&json, json.tokens, &id) && id == mixedExpected[i]);
        free(json.tokens);
    }
    unsigned snapshot[162];
    for (unsigned i = 0; i < 101; i++) snapshot[i] = 1001 + i;
    for (unsigned i = 0; i < 61; i++) snapshot[101 + i] = CLASSIC_CHAMPION_KEYS[i] * 1000 + 301;
    assert(keepStandardSkinIds(snapshot, 162) == 101);
    for (unsigned i = 0; i < 101; i++) assert(snapshot[i] == 1001 + i);
    assert(keepStandardSkinIds(snapshot, 101) == 101);

    assert(jsonParse(&json, "{\"summonerId\":\"9223372036854775809\",\"name\":\"\\u963f\\u72f8\"}"));
    assert(jsonUnsigned(&json, jsonField(&json, json.tokens, "summonerId")) == UINT64_C(9223372036854775809));
    free(json.tokens);
    assert(jsonParse(&json, "{\"id\":1001,\"ownership\":{\"owned\":\"true\"}}"));
    unsigned ignored;
    assert(!jsonOwnedSkin(&json, json.tokens, &ignored));
    free(json.tokens);
    for (size_t i = 0; i < sizeof(response) - 1; i++) {
        char truncated[sizeof(response)];
        memcpy(truncated, response, i);
        truncated[i] = 0;
        assert(!jsonParse(&json, truncated));
        free(json.tokens);
    }
    unsigned random = 91;
    for (int i = 0; i < 20000; i++) {
        char input[40];
        size_t length = (size_t)i % sizeof(input);
        for (size_t j = 0; j < length; j++) {
            random = random * 1664525u + 1013904223u;
            input[j] = (char)(random >> 24);
        }
        input[length] = 0;
        (void)jsonParse(&json, input);
        free(json.tokens);
    }
    puts("PASS: permanent skin ownership, Classic imports and snapshots, 64-bit summoner ID, and malformed input");
}
