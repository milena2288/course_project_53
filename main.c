#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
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
static bool write_events(FILE *dest, const Event events[], size_t count);
static bool process_batch(FILE *archive, const Event buffer[], size_t count,
                          int threshold, size_t *written);

int main(int argc, char **argv)
{
    int threshold = 10;
    if (argc > 3 || (argc >= 2 && !number(argv[1], &threshold)))
    {
        fputs("Usage: archive [nonnegative_threshold [new_archive_path]]\n"
              "Example: archive 10 run2.txt\n", stderr);
        return 1;
    }
    const char *path = argc == 3 ? argv[2] : "archive.txt";
    FILE *archive = fopen(path, "wx");
    if (archive == NULL)
    {
        perror(path);
        fputs("Choose a new file name in a writable folder.\n", stderr);
        return 1;
    }

    bool ok = true;
    size_t written = 0;
    char line[LINE_SIZE];
    Event buffer[CAPACITY];
    size_t count = 0;
    size_t received = 0;
    size_t invalid = 0;

    fprintf(stderr, "Document service | jobs > %d | archive: %s\n"
            "Enter one event per line: HH:MM node jobs errors\n"
            "Example: 09:00 1 12 3\n"
            "Finish keyboard input: Ctrl+Z then Enter on Windows, Ctrl+D on Unix.\n",
            threshold, path);
    while (fgets(line, sizeof line, stdin))
    {
        ++received;
        bool too_long = false;
        if (!strchr(line, '\n'))
        {
            /* Дочитываем остаток длинной строки, чтобы учесть её один раз. */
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
            fprintf(stderr, "Invalid line %zu: %s\n", received,
                    too_long ? "limit is 127 characters."
                             : "expected H:MM or HH:MM (00:00 to 23:59), then three "
                               "nonnegative integers: node jobs errors. Example: 09:00 1 12 3");
            continue;
        }
        buffer[count++] = event;
        if (should_archive(count))
        {
            ok = process_batch(archive, buffer, count, threshold, &written);
            if (!ok)
            {
                break;
            }
            count = 0;
        }
    }

    if (ferror(stdin))
    {
        perror("Input");
        ok = false;
    }
    /* По окончании ввода записываем остаток партии. */
    if (ok && count > 0)
    {
        ok = process_batch(archive, buffer, count, threshold, &written);
    }
    if (fclose(archive) != 0)
    {
        ok = false;
    }
    if (!ok)
    {
        fputs("I/O error; discarding incomplete archive.\n", stderr);
        if (remove(path) != 0)
        {
            perror(path);
        }
        return 1;
    }
    size_t valid = received - invalid;
    printf("Received=%zu invalid=%zu before_filter=%zu duplicates=%zu written=%zu\n",
           received, invalid, valid, valid - written, written);
    return 0;
}

static bool number(const char *text, int *out)
{
    if (text[0] == '\0')
    {
        return false;
    }

    int value = 0;
    for (size_t i = 0; text[i] != '\0'; ++i)
    {
        if (text[i] < '0' || text[i] > '9')
        {
            return false;
        }
        int digit = text[i] - '0';
        /* Проверяем границу до умножения, пока результат помещается в int. */
        if (value > (INT_MAX - digit) / 10)
        {
            return false;
        }
        value = value * 10 + digit;
    }

    *out = value;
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
        /* Сравниваем только с сохранёнными записями текущей партии. */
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
        /* При равном числе ошибок сохраняется порядок поступления. */
        while (j > 0 && events[j - 1].errors < key.errors)
        {
            events[j] = events[j - 1];
            --j;
        }
        events[j] = key;
    }
}

static bool write_events(FILE *dest, const Event events[], size_t count)
{
    for (size_t i = 0; i < count; ++i)
    {
        const Event e = events[i];
        if (fprintf(dest, "%02d:%02d %d %d %d\n", e.h, e.m, e.node, e.jobs, e.errors) < 0)
        {
            return false;
        }
    }
    return true;
}

static bool process_batch(FILE *archive, const Event buffer[], size_t count,
                          int threshold, size_t *written)
{
    Event kept[CAPACITY];
    size_t unique = filter_duplicates(buffer, count, kept);
    Event hits[CAPACITY];
    size_t found = find_above(kept, unique, threshold, hits);
    sort_errors(kept, unique);
    if (!write_events(archive, kept, unique))
    {
        return false;
    }
    if (printf("Batch: input=%zu removed=%zu written=%zu; jobs > %d: %zu\n",
               count, count - unique, unique, threshold, found) < 0
        || !write_events(stdout, hits, found))
    {
        return false;
    }
    *written += unique;
    return true;
}
