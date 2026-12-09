#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum
{
    LINE_SIZE = 128,
    CAPACITY = 10
};

typedef struct Event
{
    int h, m, node, jobs, errors;
} Event;

static bool number(const char *text, int *out);
static bool parse_event(const char *line, Event *out);
static bool should_archive(size_t count);
static bool is_duplicate(Event a, Event b);
static size_t filter_duplicates(const Event input[], size_t count, Event kept[]);
static size_t find_above(const Event events[], size_t count, int threshold, Event hits[]);
static void sort_errors(Event events[], size_t count);
static void process_batch(const Event buffer[], size_t count, int threshold);
static void print_event(Event event);

int main(int argc, char **argv)
{
    int threshold = 10;
    if (argc > 2 || (argc == 2 && !number(argv[1], &threshold)))
    {
        fputs("Usage: archive [nonnegative_threshold]\n", stderr);
        return 1;
    }
    char line[LINE_SIZE];
    Event buffer[CAPACITY];
    size_t count = 0;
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
        buffer[count++] = event;
        if (should_archive(count))
        {
            process_batch(buffer, count, threshold);
            count = 0;
        }
    }

    if (ferror(stdin))
    {
        perror("Input");
        return 1;
    }
    printf("Pending: %zu\n", count);
    if (count > 0)
    {
        process_batch(buffer, count, threshold);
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
    if (sscanf(time, "%2[0-9]:%2[0-9]%c", hour, minute, &extra) != 2 || strlen(minute) != 2)
    {
        return false;
    }

    Event event;
    if (!number(hour, &event.h) || event.h > 23 || !number(minute, &event.m) || event.m > 59 || !number(node, &event.node) || !number(jobs, &event.jobs) || !number(errors, &event.errors))
    {
        return false;
    }

    *out = event;
    return true;
}

static bool should_archive(size_t count)
{
    return count * 100 >= CAPACITY * 70;
}

static bool is_duplicate(Event a, Event b)
{
    int difference = a.errors - b.errors;
    return a.node == b.node && a.jobs == b.jobs
        && difference >= -1 && difference <= 1;
}

static size_t filter_duplicates(const Event input[], size_t count, Event kept[])
{
    size_t used = 0;
    for (size_t i = 0; i < count; ++i)
    {
        size_t j = 0;
        while (j < used && !is_duplicate(input[i], kept[j]))
        {
            ++j;
        }
        if (j == used)
        {
            kept[used++] = input[i];
        }
    }
    return used;
}

static size_t find_above(const Event events[], size_t count, int threshold, Event hits[])
{
    size_t found = 0;
    for (size_t i = 0; i < count; ++i)
    {
        if (events[i].jobs > threshold)
        {
            hits[found++] = events[i];
        }
    }
    return found;
}

static void sort_errors(Event events[], size_t count)
{
    for (size_t i = 1; i < count; ++i)
    {
        Event key = events[i];
        size_t j = i;
        while (j > 0 && events[j - 1].errors < key.errors)
        {
            events[j] = events[j - 1];
            --j;
        }
        events[j] = key;
    }
}

static void process_batch(const Event buffer[], size_t count, int threshold)
{
    Event kept[CAPACITY];
    size_t unique = filter_duplicates(buffer, count, kept);
    Event hits[CAPACITY];
    size_t found = find_above(kept, unique, threshold, hits);
    sort_errors(kept, unique);
    printf("Batch: %zu\n", count);
    printf("Unique: %zu\n", unique);
    for (size_t i = 0; i < unique; ++i)
    {
        print_event(kept[i]);
    }
    printf("Above %d: %zu\n", threshold, found);
    for (size_t i = 0; i < found; ++i)
    {
        print_event(hits[i]);
    }
}

static void print_event(Event event)
{
    printf("Time: %02d:%02d\n", event.h, event.m);
    printf("Node: %d\n", event.node);
    printf("Jobs: %d\n", event.jobs);
    printf("Errors: %d\n", event.errors);
}
