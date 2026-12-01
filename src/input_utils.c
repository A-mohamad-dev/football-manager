#include "input_utils.h"

#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE_BUFFER_SIZE 256

char *trim_whitespace(char *text) {
    while (isspace((unsigned char)*text)) {
        text++;
    }
    size_t length = strlen(text);
    while (length > 0 && isspace((unsigned char)text[length - 1])) {
        text[--length] = '\0';
    }
    return text;
}

bool parse_int(const char *text, int min, int max, int *out) {
    char *end;
    errno = 0;
    long value = strtol(text, &end, 10);

    if (end == text || *end != '\0') {
        return false;
    }
    if (errno == ERANGE || value < min || value > max) {
        return false;
    }
    *out = (int)value;
    return true;
}

bool parse_double(const char *text, double min, double max, double *out) {
    char *end;
    errno = 0;
    double value = strtod(text, &end);

    if (end == text || *end != '\0') {
        return false;
    }
    if (errno == ERANGE) {
        return false;
    }

    if (!(value >= min && value <= max)) {
        return false;
    }
    *out = value;
    return true;
}

int compare_ignore_case(const char *a, const char *b) {
    while (*a != '\0' && *b != '\0') {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb) {
            return ca - cb;
        }
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

typedef enum { LINE_OK, LINE_EOF, LINE_TOO_LONG } LineStatus;

static LineStatus get_line(char *buf, size_t size) {
    if (fgets(buf, (int)size, stdin) == NULL) {
        return LINE_EOF;
    }
    size_t length = strlen(buf);
    if (length > 0 && buf[length - 1] == '\n') {
        buf[length - 1] = '\0';
        return LINE_OK;
    }
    if (feof(stdin)) {
        return LINE_OK;
    }

    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
    }
    return LINE_TOO_LONG;
}

static bool prompt_line(const char *prompt, char *buf, size_t size) {
    for (;;) {
        printf("%s", prompt);
        fflush(stdout);

        LineStatus status = get_line(buf, size);
        if (status == LINE_EOF) {
            printf("\n");
            return false;
        }
        if (status == LINE_OK) {
            return true;
        }
        printf("  That line is too long. Please try again.\n");
    }
}

bool read_int(const char *prompt, int min, int max, int *out) {
    char buf[LINE_BUFFER_SIZE];
    for (;;) {
        if (!prompt_line(prompt, buf, sizeof buf)) {
            return false;
        }
        if (parse_int(trim_whitespace(buf), min, max, out)) {
            return true;
        }
        printf("  Invalid input. Please enter a whole number from %d to %d.\n", min, max);
    }
}

bool read_double(const char *prompt, double min, double max, double *out) {
    char buf[LINE_BUFFER_SIZE];
    for (;;) {
        if (!prompt_line(prompt, buf, sizeof buf)) {
            return false;
        }
        if (parse_double(trim_whitespace(buf), min, max, out)) {
            return true;
        }
        printf("  Invalid input. Please enter a number from %.0f to %.0f (use a dot, e.g. 12.5).\n",
               min, max);
    }
}

bool read_string(const char *prompt, char *out, size_t size) {
    if (out == NULL || size == 0) {
        return false;
    }

    char buf[LINE_BUFFER_SIZE];
    for (;;) {
        if (!prompt_line(prompt, buf, sizeof buf)) {
            return false;
        }
        char *text = trim_whitespace(buf);

        if (*text == '\0') {
            printf("  Input must not be empty.\n");
        } else if (strchr(text, ';') != NULL) {
            printf("  The character ';' is not allowed (it separates fields in the CSV file).\n");
        } else if (strlen(text) >= size) {
            printf("  Too long (at most %lu characters).\n", (unsigned long)(size - 1));
        } else {
            snprintf(out, size, "%s", text);
            return true;
        }
    }
}

bool read_yes_no(const char *prompt, bool *out) {
    char buf[LINE_BUFFER_SIZE];
    for (;;) {
        if (!prompt_line(prompt, buf, sizeof buf)) {
            return false;
        }
        char *text = trim_whitespace(buf);

        if (compare_ignore_case(text, "y") == 0 || compare_ignore_case(text, "yes") == 0) {
            *out = true;
            return true;
        }
        if (compare_ignore_case(text, "n") == 0 || compare_ignore_case(text, "no") == 0) {
            *out = false;
            return true;
        }
        printf("  Please answer with y or n.\n");
    }
}
