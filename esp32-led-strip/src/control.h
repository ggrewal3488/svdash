#pragma once
#include <stddef.h>

// Applies one lowercase command such as "bright 80". Modifies `line`.
// Returns false if the command is invalid.
bool applyCommand(char *line);

// Writes the current settings to `out` as JSON.
void stateJson(char *out, size_t size);
