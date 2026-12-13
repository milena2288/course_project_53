#include "event.h"
#include <string.h>

int main(void)
{
    char line[LINE_SIZE];
    int mode;
    int threshold;
    int count = 0;
    long long received = 0, invalid = 0, written = 0;
    Event buffer[CAPACITY];
    FILE *input = stdin;
    FILE *archive;
    int ok = 1;

    printf("Архив событий. Вариант 53\n");
    printf("1 — ввод с клавиатуры\n2 — файл examples/events.txt\n");
    printf("3 — файл examples/invalid.txt\n0 — выход\n");
    printf("При запуске обработки файл archive.txt будет создан заново.\n");
    printf("Номер режима: ");
    if (fgets(line, LINE_SIZE, stdin) == NULL)
        return 1;
    line[strcspn(line, "\r\n")] = '\0';
    if (strlen(line) >= LINE_SIZE - 1 || !number(line, &mode) || mode > 3)
    {
        printf("Нужен номер от 0 до 3.\n");
        return 1;
    }
    if (mode == 0)
        return 0;

    printf("Порог числа заданий (например, 10): ");
    if (fgets(line, LINE_SIZE, stdin) == NULL)
        return 1;
    line[strcspn(line, "\r\n")] = '\0';
    if (strlen(line) >= LINE_SIZE - 1 || !number(line, &threshold))
    {
        printf("Порог должен быть целым неотрицательным числом.\n");
        return 1;
    }
    if (mode == 2)
        input = fopen("examples/events.txt", "r");
    if (mode == 3)
        input = fopen("examples/invalid.txt", "r");
    if (input == NULL)
    {
        printf("Не удалось открыть входной файл. Проверьте папку examples.\n");
        return 1;
    }
    archive = fopen("archive.txt", "w");
    if (archive == NULL)
    {
        printf("Не удалось создать archive.txt.\n");
        if (input != stdin)
            fclose(input);
        return 1;
    }
    if (mode == 1)
        printf("Ввод: часы:минуты узел задания ошибки. Пример: 09:00 1 12 3\n"
               "Для окончания введите слово конец или пустую строку.\n");
    while (fgets(line, LINE_SIZE, input) != NULL)
    {
        int too_long = 0;
        if (strchr(line, '\n') == NULL)
        {
            int ch = fgetc(input);
            while (ch != EOF && ch != '\n')
            {
                too_long = 1;
                ch = fgetc(input);
            }
        }
        line[strcspn(line, "\r\n")] = '\0';
        if (mode == 1 && !too_long && (line[0] == '\0' || strcmp(line, "конец") == 0))
            break;
        ++received;
        Event event;
        if (too_long || !parse_event(line, &event))
        {
            ++invalid;
            printf("Ошибка в строке %lld. Время от 0:00 до 23:59, затем три целых числа от нуля.\n", received);
            continue;
        }
        buffer[count++] = event;
        if (should_archive(count))
        {
            ok = process_batch(archive, buffer, count, threshold, &written);
            if (!ok)
                break;
            count = 0;
        }
    }
    if (ferror(input))
        ok = 0;
    if (input != stdin)
        fclose(input);
    /* В конце ввода записываем даже неполную партию. */
    if (ok && count > 0)
        ok = process_batch(archive, buffer, count, threshold, &written);
    if (fclose(archive) != 0)
        ok = 0;
    if (!ok)
    {
        remove("archive.txt");
        printf("Ошибка чтения или записи. Архив не готов.\n");
        return 1;
    }
    printf("Получено: %lld. Ошибок ввода: %lld. До фильтра: %lld.\n",
           received, invalid, received - invalid);
    printf("Повторов: %lld. Записано: %lld. Файл: archive.txt\n",
           received - invalid - written, written);
    return 0;
}
