#ifndef JSON_PARSER_H
#define JSON_PARSER_H

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    JSON_NULL,
    JSON_BOOLEAN,
    JSON_NUMBER,
    JSON_STRING,
    JSON_ARRAY,
    JSON_OBJECT
} JsonType;

typedef struct JsonValue JsonValue;

typedef struct {
    int line;
    int column;
    char message[256];
} JsonError;

typedef struct JsonProperty {
    char* key;
    JsonValue* value;
    struct JsonProperty* next;
} JsonProperty;

typedef struct JsonArrayElement {
    JsonValue* value;
    struct JsonArrayElement* next;
} JsonArrayElement;

struct JsonValue {
    JsonType type;
    union {
        bool boolean;
        double number;
        char* string;
        JsonArrayElement* array;
        JsonProperty* object;
    } data;
};

JsonValue* json_parse(const char* json);
JsonValue* json_parse_ex(const char* json, JsonError* error);
void json_free(JsonValue* value);
void json_print(JsonValue* value, int indent);

#endif // JSON_PARSER_H
