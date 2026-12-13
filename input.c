#include "event.h"
#include <limits.h>
#include <string.h>

int number(const char *text, int *out)
{
    if (text[0] == '\0')
    {
        return 0;
    }

    int value = 0;
    for (int i = 0; text[i] != '\0'; ++i)
    {
        if (text[i] < '0' || text[i] > '9')
        {
            return 0;
        }
        int digit = text[i] - '0';
        /* Проверяем границу до умножения, пока результат помещается в int. */
        if (value > (INT_MAX - digit) / 10)
        {
            return 0;
        }
        value = value * 10 + digit;
    }

    *out = value;
    return 1;
}

int parse_event(const char *line, Event *out)
{
    char time[LINE_SIZE], node[LINE_SIZE], jobs[LINE_SIZE], errors[LINE_SIZE];
    char extra;
    if (sscanf(line, "%127s %127s %127s %127s %c",
               time, node, jobs, errors, &extra) != 4)
    {
        return 0;
    }

    char *colon = strchr(time, ':');
    if (colon == NULL || colon == time || colon - time > 2 || strlen(colon + 1) != 2)
    {
        return 0;
    }
    *colon = '\0';

    Event event;
    if (!number(time, &event.h) || event.h > 23
        || !number(colon + 1, &event.m) || event.m > 59
        || !number(node, &event.node) || !number(jobs, &event.jobs)
        || !number(errors, &event.errors))
    {
        return 0;
    }

    *out = event;
    return 1;
}
