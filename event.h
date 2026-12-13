#ifndef EVENT_H
#define EVENT_H

#include <stdio.h>

#define LINE_SIZE 128
#define CAPACITY 10

typedef struct Event
{
    int h, m, node, jobs, errors;
} Event;

int number(const char *text, int *out);
int parse_event(const char *line, Event *out);
int should_archive(int count);
int is_duplicate(Event a, Event b);
int filter_duplicates(const Event input[], int count, Event kept[]);
int find_above(const Event events[], int count, int threshold, Event hits[]);
void sort_errors(Event events[], int count);
int write_events(FILE *dest, const Event events[], int count);
int process_batch(FILE *archive, const Event buffer[], int count,
                  int threshold, long long *written);


#endif
