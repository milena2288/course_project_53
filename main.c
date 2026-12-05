#include <stdio.h>

typedef struct Event
{
    int h, m, node, jobs, errors;
} Event;

static void print_event(Event event);

int main(void)
{
    char line[128];
    Event event;
    char extra;

    if (!fgets(line, sizeof line, stdin))
    {
        return 1;
    }

    /* Read one message from the example log. */
    if (sscanf(line, "%2d:%2d %9d %9d %9d %c",
               &event.h, &event.m, &event.node, &event.jobs, &event.errors,
               &extra) != 5)
    {
        puts("Invalid message");
        return 1;
    }

    print_event(event);
    return 0;
}

static void print_event(Event event)
{
    printf("Time: %02d:%02d\n", event.h, event.m);
    printf("Node: %d\n", event.node);
    printf("Jobs: %d\n", event.jobs);
    printf("Errors: %d\n", event.errors);
}
