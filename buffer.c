#include "event.h"

int should_archive(int count)
{
    return count * 100 >= CAPACITY * 70;
}

int is_duplicate(Event a, Event b)
{
    int difference = a.errors - b.errors;
    return a.node == b.node && a.jobs == b.jobs
        && difference >= -1 && difference <= 1;
}

int filter_duplicates(const Event input[], int count, Event kept[])
{
    int used = 0;
    for (int i = 0; i < count; ++i)
    {
        int j = 0;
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

int find_above(const Event events[], int count, int threshold, Event hits[])
{
    int found = 0;
    for (int i = 0; i < count; ++i)
    {
        if (events[i].jobs > threshold)
        {
            hits[found++] = events[i];
        }
    }
    return found;
}

void sort_errors(Event events[], int count)
{
    for (int i = 1; i < count; ++i)
    {
        Event key = events[i];
        int j = i;
        /* При равном числе ошибок сохраняется порядок поступления. */
        while (j > 0 && events[j - 1].errors < key.errors)
        {
            events[j] = events[j - 1];
            --j;
        }
        events[j] = key;
    }
}
