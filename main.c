#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LINE_SIZE = 128 };

typedef struct Event
{
    int h, m, node, jobs, errors;
} Event;

static bool number(const char *text, int *out);
static bool parse_event(const char *line, Event *out);
static void print_event(Event event);

int main(void)
{
    char line[LINE_SIZE];
    size_t received = 0;
    size_t invalid = 0;

    while (fgets(line, sizeof line, stdin))
    {
        ++received;
        bool too_long = false;
        if (!strchr(line, '\n'))
        {
            int ch = getchar();
            too_long = ch != EOF && ch != '\n';
            while (ch != EOF && ch != '\n')
            {
                ch = getchar();
            }
        }

        Event event;
        if (too_long || !parse_event(line, &event))
        {
            ++invalid;
            fprintf(stderr, "Invalid line %zu\n", received);
            continue;
        }
        print_event(event);
    }

    if (ferror(stdin))
    {
        perror("Input");
        return 1;
    }
    printf("Received: %zu, invalid: %zu\n", received, invalid);
    return 0;
}

static bool number(const char *text, int *out)
{
    if (!isdigit((unsigned char)text[0]))
    {
        return false;
    }

    char *end;
    errno = 0;
    long value = strtol(text, &end, 10);
    if (*end != '\0' || errno == ERANGE || value > INT_MAX)
    {
        return false;
    }

    *out = (int)value;
    return true;
}

static bool parse_event(const char *line, Event *out)
{
    char time[LINE_SIZE], node[LINE_SIZE], jobs[LINE_SIZE], errors[LINE_SIZE];
    char extra;
    if (sscanf(line, "%127s %127s %127s %127s %c",
               time, node, jobs, errors, &extra) != 4)
    {
        return false;
    }

    char hour[3], minute[3];
    if (sscanf(time, "%2[0-9]:%2[0-9]%c", hour, minute, &extra) != 2
        || strlen(minute) != 2)
    {
        return false;
    }

    Event event;
    if (!number(hour, &event.h) || event.h > 23
        || !number(minute, &event.m) || event.m > 59
        || !number(node, &event.node) || !number(jobs, &event.jobs)
        || !number(errors, &event.errors))
    {
        return false;
    }

    *out = event;
    return true;
}

static void print_event(Event event)
{
    printf("Time: %02d:%02d\n", event.h, event.m);
    printf("Node: %d\n", event.node);
    printf("Jobs: %d\n", event.jobs);
    printf("Errors: %d\n", event.errors);
}
