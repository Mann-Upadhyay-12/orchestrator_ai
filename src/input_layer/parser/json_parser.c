#include "parser/json_parser.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

typedef struct {
    const char* start;
    const char* current;
    JsonError* error;
} ParserContext;

static void set_error(ParserContext* ctx, const char* fmt, ...) {
    if (!ctx->error) return;
    
    // Calculate line and column
    int line = 1;
    int col = 1;
    for (const char* p = ctx->start; p < ctx->current; p++) {
        if (*p == '\n') {
            line++;
            col = 1;
        } else {
            col++;
        }
    }
    ctx->error->line = line;
    ctx->error->column = col;

    va_list args;
    va_start(args, fmt);
    vsnprintf(ctx->error->message, sizeof(ctx->error->message), fmt, args);
    va_end(args);
}

static void skip_whitespace(ParserContext* ctx) {
    while (*ctx->current && isspace(*ctx->current)) {
        ctx->current++;
    }
}

static char* parse_string_literal(ParserContext* ctx) {
    if (*ctx->current != '"') {
        set_error(ctx, "Expected '\"'");
        return NULL;
    }
    ctx->current++;
    
    // Pass 1: Measure length with escapes
    size_t len = 0;
    const char* p = ctx->current;
    while (*p && *p != '"') {
        if (*p == '\\') {
            p++;
            if (!*p) {
                set_error(ctx, "Unterminated escape sequence");
                return NULL;
            }
        }
        p++;
        len++;
    }
    if (*p != '"') {
        set_error(ctx, "Unterminated string");
        return NULL;
    }

    char* str = malloc(len + 1);
    char* dest = str;
    while (*ctx->current && *ctx->current != '"') {
        if (*ctx->current == '\\') {
            ctx->current++;
            switch (*ctx->current) {
                case '"':  *dest++ = '"';  break;
                case '\\': *dest++ = '\\'; break;
                case '/':  *dest++ = '/';  break;
                case 'b':  *dest++ = '\b'; break;
                case 'f':  *dest++ = '\f'; break;
                case 'n':  *dest++ = '\n'; break;
                case 'r':  *dest++ = '\r'; break;
                case 't':  *dest++ = '\t'; break;
                case 'u': {
                    unsigned int code = 0;
                    for (int i = 0; i < 4; i++) {
                        ctx->current++;
                        char c = *ctx->current;
                        code <<= 4;
                        if (c >= '0' && c <= '9') code |= (c - '0');
                        else if (c >= 'a' && c <= 'f') code |= (10 + c - 'a');
                        else if (c >= 'A' && c <= 'F') code |= (10 + c - 'A');
                        else {
                            set_error(ctx, "Invalid unicode escape");
                            free(str);
                            return NULL;
                        }
                    }
                    if (code <= 0x7F) {
                        *dest++ = (char)code;
                    } else if (code <= 0x7FF) {
                        *dest++ = (char)(0xC0 | (code >> 6));
                        *dest++ = (char)(0x80 | (code & 0x3F));
                    } else {
                        *dest++ = (char)(0xE0 | (code >> 12));
                        *dest++ = (char)(0x80 | ((code >> 6) & 0x3F));
                        *dest++ = (char)(0x80 | (code & 0x3F));
                    }
                    break;
                }
                default:
                    set_error(ctx, "Invalid escape sequence '\\%c'", *ctx->current);
                    free(str);
                    return NULL;
            }
        } else {
            *dest++ = *ctx->current;
        }
        ctx->current++;
    }
    *dest = '\0';
    ctx->current++; // skip closing quote
    return str;
}

static JsonValue* parse_value(ParserContext* ctx);

static JsonValue* parse_object(ParserContext* ctx) {
    if (*ctx->current != '{') {
        set_error(ctx, "Expected '{'");
        return NULL;
    }
    ctx->current++;
    skip_whitespace(ctx);

    JsonValue* value = malloc(sizeof(JsonValue));
    value->type = JSON_OBJECT;
    value->data.object = NULL;
    JsonProperty** last_prop = &value->data.object;

    if (*ctx->current == '}') {
        ctx->current++;
        return value;
    }

    while (true) {
        skip_whitespace(ctx);
        char* key = parse_string_literal(ctx);
        if (!key) goto error;

        skip_whitespace(ctx);
        if (*ctx->current != ':') {
            set_error(ctx, "Expected ':' after key");
            free(key);
            goto error;
        }
        ctx->current++;

        JsonValue* val = parse_value(ctx);
        if (!val) {
            free(key);
            goto error;
        }

        JsonProperty* prop = malloc(sizeof(JsonProperty));
        prop->key = key;
        prop->value = val;
        prop->next = NULL;
        *last_prop = prop;
        last_prop = &prop->next;

        skip_whitespace(ctx);
        if (*ctx->current == ',') {
            ctx->current++;
        } else if (*ctx->current == '}') {
            ctx->current++;
            return value;
        } else {
            set_error(ctx, "Expected ',' or '}'");
            goto error;
        }
    }

error:
    json_free(value);
    return NULL;
}

static JsonValue* parse_array(ParserContext* ctx) {
    if (*ctx->current != '[') {
        set_error(ctx, "Expected '['");
        return NULL;
    }
    ctx->current++;
    skip_whitespace(ctx);

    JsonValue* value = malloc(sizeof(JsonValue));
    value->type = JSON_ARRAY;
    value->data.array = NULL;
    JsonArrayElement** last_elem = &value->data.array;

    if (*ctx->current == ']') {
        ctx->current++;
        return value;
    }

    while (true) {
        JsonValue* val = parse_value(ctx);
        if (!val) goto error;

        JsonArrayElement* elem = malloc(sizeof(JsonArrayElement));
        elem->value = val;
        elem->next = NULL;
        *last_elem = elem;
        last_elem = &elem->next;

        skip_whitespace(ctx);
        if (*ctx->current == ',') {
            ctx->current++;
        } else if (*ctx->current == ']') {
            ctx->current++;
            return value;
        } else {
            set_error(ctx, "Expected ',' or ']'");
            goto error;
        }
    }

error:
    json_free(value);
    return NULL;
}

static JsonValue* parse_value(ParserContext* ctx) {
    skip_whitespace(ctx);
    if (*ctx->current == '{') return parse_object(ctx);
    if (*ctx->current == '[') return parse_array(ctx);
    if (*ctx->current == '"') {
        char* str = parse_string_literal(ctx);
        if (!str) return NULL;
        JsonValue* val = malloc(sizeof(JsonValue));
        val->type = JSON_STRING;
        val->data.string = str;
        return val;
    }
    if (isdigit(*ctx->current) || *ctx->current == '-') {
        char* end;
        double num = strtod(ctx->current, &end);
        if (ctx->current == end) {
            set_error(ctx, "Invalid number");
            return NULL;
        }
        ctx->current = end;
        JsonValue* val = malloc(sizeof(JsonValue));
        val->type = JSON_NUMBER;
        val->data.number = num;
        return val;
    }
    if (strncmp(ctx->current, "true", 4) == 0) {
        ctx->current += 4;
        JsonValue* val = malloc(sizeof(JsonValue));
        val->type = JSON_BOOLEAN;
        val->data.boolean = true;
        return val;
    }
    if (strncmp(ctx->current, "false", 5) == 0) {
        ctx->current += 5;
        JsonValue* val = malloc(sizeof(JsonValue));
        val->type = JSON_BOOLEAN;
        val->data.boolean = false;
        return val;
    }
    if (strncmp(ctx->current, "null", 4) == 0) {
        ctx->current += 4;
        JsonValue* val = malloc(sizeof(JsonValue));
        val->type = JSON_NULL;
        return val;
    }
    
    set_error(ctx, "Unexpected character '%c'", *ctx->current);
    return NULL;
}

JsonValue* json_parse_ex(const char* json, JsonError* error) {
    ParserContext ctx = {json, json, error};
    JsonValue* value = parse_value(&ctx);
    if (value) {
        skip_whitespace(&ctx);
        if (*ctx.current != '\0') {
            set_error(&ctx, "Trailing characters after JSON");
            json_free(value);
            return NULL;
        }
    }
    return value;
}

JsonValue* json_parse(const char* json) {
    return json_parse_ex(json, NULL);
}

void json_free(JsonValue* value) {
    if (!value) return;
    switch (value->type) {
        case JSON_STRING:
            free(value->data.string);
            break;
        case JSON_ARRAY: {
            JsonArrayElement* elem = value->data.array;
            while (elem) {
                JsonArrayElement* next = elem->next;
                json_free(elem->value);
                free(elem);
                elem = next;
            }
            break;
        }
        case JSON_OBJECT: {
            JsonProperty* prop = value->data.object;
            while (prop) {
                JsonProperty* next = prop->next;
                free(prop->key);
                json_free(prop->value);
                free(prop);
                prop = next;
            }
            break;
        }
        default: break;
    }
    free(value);
}

void json_print(JsonValue* value, int indent) {
    if (!value) return;
    for (int i = 0; i < indent; i++) printf("  ");
    switch (value->type) {
        case JSON_NULL: printf("null\n"); break;
        case JSON_BOOLEAN: printf("%s\n", value->data.boolean ? "true" : "false"); break;
        case JSON_NUMBER: printf("%f\n", value->data.number); break;
        case JSON_STRING: printf("\"%s\"\n", value->data.string); break;
        case JSON_ARRAY:
            printf("[\n");
            for (JsonArrayElement* elem = value->data.array; elem; elem = elem->next) {
                json_print(elem->value, indent + 1);
            }
            for (int i = 0; i < indent; i++) printf("  ");
            printf("]\n");
            break;
        case JSON_OBJECT:
            printf("{\n");
            for (JsonProperty* prop = value->data.object; prop; prop = prop->next) {
                for (int i = 0; i < indent + 1; i++) printf("  ");
                printf("\"%s\": ", prop->key);
                json_print(prop->value, 0);
            }
            for (int i = 0; i < indent; i++) printf("  ");
            printf("}\n");
            break;
    }
}
