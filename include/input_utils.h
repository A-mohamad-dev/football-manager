#ifndef INPUT_UTILS_H
#define INPUT_UTILS_H

#include <stdbool.h>
#include <stddef.h>

bool parse_int(const char *text, int min, int max, int *out);

bool parse_double(const char *text, double min, double max, double *out);

char *trim_whitespace(char *text);

int compare_ignore_case(const char *a, const char *b);

bool read_int(const char *prompt, int min, int max, int *out);
bool read_double(const char *prompt, double min, double max, double *out);

bool read_string(const char *prompt, char *out, size_t size);

bool read_yes_no(const char *prompt, bool *out);

#endif
