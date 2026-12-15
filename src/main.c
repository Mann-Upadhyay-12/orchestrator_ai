#include "input_layer/parser/json_parser.h"
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    printf("--- Orchestrator AI Starting ---\n");

    if (argc < 2) {
        printf("Usage: %s <command_json_string_or_file>\n", argv[0]);
        return EXIT_FAILURE;
    }

    const char* input = argv[1];
    JsonError error;
    JsonValue* root = json_parse_ex(input, &error);

    if (!root) {
        printf("Error: Failed to parse input JSON at %d:%d - %s\n", 
               error.line, error.column, error.message);
        return EXIT_FAILURE;
    }

    printf("Successfully parsed command structure.\n");
    json_print(root, 0);
    
    // Future: Phase 1.2 - Schema Validation
    // Future: Phase 2 - Security Audit
    // Future: Phase 3 - Execution

    json_free(root);
    return EXIT_SUCCESS;
}
