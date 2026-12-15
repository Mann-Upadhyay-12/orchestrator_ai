#include "parser/json_parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>

void test_file(const char* filename) {
    FILE* f = fopen(filename, "rb");
    if (!f) {
        printf("Could not open file %s\n", filename);
        return;
    }

    fseek(f, 0, SEEK_END);
    long fsize = ftell(f);
    fseek(f, 0, SEEK_SET);

    char* string = malloc(fsize + 1);
    fread(string, fsize, 1, f);
    fclose(f);
    string[fsize] = 0;

    printf("\n--- Testing File: %s ---\n", filename);
    printf("Raw Content:\n%s\n", string);

    JsonError error;
    JsonValue* value = json_parse_ex(string, &error);
    if (value) {
        printf("\nParsed Structure:\n");
        json_print(value, 0);
        printf("\nRESULT: PASS\n");
        json_free(value);
    } else {
        printf("\nRESULT: FAIL - %s at %d:%d\n", error.message, error.line, error.column);
    }
    printf("------------------------------------------\n");
    free(string);
}

int main() {
    const char* test_dir = "tests";
    struct dirent* entry;
    DIR* dp = opendir(test_dir);

    if (dp == NULL) {
        perror("opendir");
        return 1;
    }

    printf("=== Orchestrator JSON Parser Test Suite ===\n");
    while ((entry = readdir(dp))) {
        if (strstr(entry->d_name, ".json")) {
            char path[512];
            snprintf(path, sizeof(path), "%s/%s", test_dir, entry->d_name);
            test_file(path);
        }
    }

    closedir(dp);
    return 0;
}
