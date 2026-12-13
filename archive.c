#include "event.h"

int write_events(FILE *dest, const Event events[], int count)
{
    for (int i = 0; i < count; ++i)
    {
        const Event e = events[i];
        if (fprintf(dest, "%02d:%02d %d %d %d\n", e.h, e.m, e.node, e.jobs, e.errors) < 0)
        {
            return 0;
        }
    }
    return 1;
}

int process_batch(FILE *archive, const Event buffer[], int count,
                  int threshold, long long *written)
{
    Event kept[CAPACITY];
    int unique = filter_duplicates(buffer, count, kept);
    Event hits[CAPACITY];
    int found = find_above(kept, unique, threshold, hits);
    sort_errors(kept, unique);
    if (!write_events(archive, kept, unique))
    {
        return 0;
    }
    if (printf("Партия: принято %d, повторов %d, записано %d. Заданий больше %d: %d\n",
               count, count - unique, unique, threshold, found) < 0
        || !write_events(stdout, hits, found))
    {
        return 0;
    }
    *written += unique;
    return 1;
}
