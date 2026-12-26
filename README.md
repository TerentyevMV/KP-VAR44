# Буферизация и архивация событий прокси-сервера (Вариант 10)

## 1. Условие задачи

Разработать программу на языке программирования C для приема, оперативной буферизации, очистки от дубликатов и периодической архивации событий (логов) прокси-сервера.

### Параметры варианта 10:
- **Уровень сложности:** 2 — средний.
- **Формат входного сообщения:** `час:минута node calls errors`
- **Структура данных `Event`:** не более 5 полей (`h`, `m`, `node`, `calls`, `errors`).
- **Регламент архивации:** регламент **2 из 3**;
  1) Интервал между первой записью и последней равен или превышает **30 минут**
  2) Заполнение оперативного буфера на **70%** и более.
  3) Количество сообщений больше или равно **100**
- **Правило удаления дубликатов:** запись считается дубликатом, если в рамках текущего буфера совпадают имя узла (`node`) и два показателя (`calls`) и (`errors`).
- **Поиск**: найти первое событие в рамках буфера по идентификатору узла.
- **Сортировка**: по узлу, затем по времени
- **Дополнительное требование:** вывести итоговую статистику по количеству полученных сообщений, записей до фильтрации, отброшенных дубликатов и сохраненных в архив записей.

---

## 2. Алгоритм работы программы

1. **Инициализация:** Настраивается кодировка консоли (UTF-8), создается оперативный буфер и структура со справочной информацией
2. **Чтение (`createEvent`):** Программа запрашивает ввод строки определенного формата. После ввода программа считывает данные и на их основе создает структуру события.
3. **Валидация (`isValidEvent`):** Программа проверяет поля созданной структуры на корректность. Значение часа не выходит за диапазон **0-23**, значение минут - за **0-59**, оба значения времени должны быть целыми. Остальные поля должны быть неотрицательными целыми числами.
4. **Проверка на заполненность (`bufferIsFull`):** Программа сравнивает счетчик записанных событий **count_events** из структуры **info** (со служебной информацией) с размером массива. В случае, если счетчик сравнялся с размером - буфер переполнен, и надо очистить (обнулить) все данные.
5. **Накопление в буфере:** Валидное событие помещается в оперативный массив `buffer` (вместимостью `SIZE_BUFFER = 100`).
6. **Проверка регламента (`reglamentIsCompleted`):** После каждого добавления проверяется условие архивации
7. **Удаление дубликатов (`deleteDuplicated`):** при выполнении регламента создается новый массив и в него попадают все уникальные события, также счетчик удаленных дубликатов **count_duplicates** из структуры **info** (со служебной информацией) обновляется. Функция возвращает количество уникальных элементов.
8. **Поиск (`searchEvent`):** Программа запрашивает идентификатор узла, по введенному значению она находит первое событие с заданным узлом и записывает его в переданную параметром переменную.
9. **Сортировка (`sortBuffer`):** Программа сортирует буфер пузырьковым методом с помощью двойного цикла.
10. **Запись в архив (`writeToArchive`):** Программа проверяет файл на успешность открытия и записывает все значения из обработанного буфера в архив записей.
11. **Выбор действий:** Программа дает пользователю выбор: выход из программы - 0, или новое заполнение буфера - все остальные клавиши.
12. **Сброс буфера и служебной информации (`reset`):**: Программа сбрасывает все данные и начинает новую итерацию цикла, если пользователь решил заполнять буфер снова.
13. **Завершение и отчет:** В итоге программа записывает обработанный буфер с записями в текстовый файл.

---

## 3. Реализация программы

```c
#include <stdio.h>
#include <locale.h>
#include <string.h>

#define SIZE_BUFFER 100
#define MIN_TIME_INTERVAL 30
#define MIN_FULLNESS 70
#define STR_SIZE 128

typedef struct {

	int h;
	int m;
	int node;
	int calls;
	int errors;

} Event;

typedef struct {

	int earliest_time;
	int latest_time;
	int count_events; // Количество попавших в буфер записей
	int count_duplicates;
	int count_archived_events;
	int count_messages; // Количество попыток сделать запись
	int count_unique;

} Info;

void init();
int readEvent(FILE* file, Event* event_ptr);
int isValidEvent(Event event, Info info);
int bufferIsFull(Info info);
void updateInfo(Event event, Info* info);
int reglamentIsCompleted(Info info);
int deleteDuplicates(Event* buffer, Event* clean, int count_events, Info* info);
int searchEvent(Event* event_list, Event* found_event, int node);
void sortBuffer(Event* event_list, int size);
int writeToArchive(Event* sort_buffer, int count_unique, Info* info);
void reset(Event* buffer, Info* info, FILE* file);

int main() {

	setlocale(LC_ALL, ".UTF-8");

	init();

	return 0;
}

void init() {

	// ИНИЦИАЛИЗАЦИЯ БУФЕРА И СТРУКТУРЫ СО СЛУЖЕБНОЙ ИНФОРМАЦИЕЙ
	Event buffer[SIZE_BUFFER];
	Info info = { 0, 0, 0, 0, 0, 0, 0 };

	puts("Вариант 44");
	puts("===========================================");
	puts("======  ПРОГРАММА АРХИВАЦИИ ЗАПИСЕЙ  ======");
	puts("===========================================\n");

	// ОТКРЫТИЕ ФАЙЛА
	FILE* input = fopen("input.txt", "r");

	if (input == NULL) {
		puts("Файл не найден, выполнение программы остановлено");
		return 0;
	}

	while (1) {

		// СОЗДАНИЕ СОБЫТИЯ
		Event event;

		int is_success_read = readEvent(input, &event); // <-- МУТИРУЮЩАЯ ФУНКЦИЯ

		if (!is_success_read) continue;

		info.count_messages++;

		// ПРОВЕРКА НА ВАЛИДНОСТЬ
		if (!isValidEvent(event, info)) continue;

		// ПРОВЕРКА НА ЗАПОЛНЕННОСТЬ БУФЕРА
		if (bufferIsFull(info)) {

			puts("Буфер переполнен, начните заполнение сначала\n");

			reset(buffer, &info, input);
			continue;
		}

		// ЗАПИСЬ СОБЫТИЯ В БУФЕР И ОБНОВЛЕНИЕ СЛУЖЕБНОЙ ИНФОРМАЦИИ
		buffer[info.count_events] = event;
		updateInfo(event, &info); // <-- МУТИРУЮЩАЯ ФУНКЦИЯ

		// ПРОВЕРКА РЕГЛАМЕНТА
		if (!reglamentIsCompleted(info)) continue;

		// УДАЛЕНИЕ ДУБЛИКАТОВ
		Event clean_buffer[SIZE_BUFFER];

		info.count_unique = deleteDuplicates(buffer, clean_buffer, info.count_events, &info);

		// ПОИСК ПЕРВОГО СОБЫТИЯ
		int node;

		printf("Введите узел, первое событие с которым хотите найти: ");
		scanf(" %d", &node);

		Event found_event;

		int is_event_found = searchEvent(clean_buffer, &found_event, node);

		if (!is_event_found) puts("События с данным узлом не существует\n");

		else printf("Первый элемент с заданным узлом: %02d:%02d %d %d %d\n\n", found_event.h, found_event.m, found_event.node, found_event.calls, found_event.errors);

		// СОРТИРОВКА СОБЫТИЙ
		puts("Производится сортировка данных буфера...\n");

		sortBuffer(clean_buffer, info.count_unique); // <-- МУТИРУЮЩАЯ ФУНКЦИЯ

		Event* sort_buffer = clean_buffer;

		// ПРОВЕРКА И ЗАПИСЬ В АРХИВ
		int is_write_success = writeToArchive(sort_buffer, info.count_unique, &info);

		if (!is_write_success) {
			puts("Выполнение программы остановлено");
			break;
		}

		puts("Записи успешно попали в архив!\n");

		// ВЫВОД СЛУЖЕБНОЙ ИНФОРМАЦИИ
		printf("Количество записанных в буфер событий: %d\n", info.count_events);
		printf("Количество отброшенных дубликатов: %d\n", info.count_duplicates);
		printf("Количество записанных в архив событий: %d\n\n", info.count_archived_events);

		break;
	};

	// ЗАКРЫТИЕ ФАЙЛА
	fclose(input);
}

int readEvent(FILE* file, Event* event_ptr) { // ВОЗВРАЩАЕТ СТАТУС ЧТЕНИЯ

	int count_fields = fscanf(file, " %02d:%02d %d %d %d", &event_ptr->h, &event_ptr->m, &event_ptr->node, &event_ptr->calls, &event_ptr->errors);

	if (count_fields != 5) return 0;

	return 1;
}

int isValidEvent(Event event, Info info) {

	short is_correct_time = (event.h >= 0 && event.h < 24) && (event.m >= 0 && event.m < 60);

	if (!is_correct_time) {

		puts("Такого времени быть не может");
		return 0;
	}

	int is_latest_time = event.h * 60 + event.m >= info.latest_time;

	if (!is_latest_time) {
		puts("Время новой записи должно быть позднее времени самой поздней существующей записи");
		return 0;
	}

	short is_correct_value = (event.node >= 0) && (event.calls >= 0) && (event.errors >= 0);

	if (!is_correct_value) {

		puts("Введите корректные данные");
		return 0;
	}

	return 1;
}

int bufferIsFull(Info info) {

	if (info.count_events >= SIZE_BUFFER) return 1;

	return 0;
}

void updateInfo(Event event, Info* info) {

	if (info->count_events == 0) {

		info->earliest_time = event.h * 60 + event.m;
	};

	info->latest_time = event.h * 60 + event.m;

	info->count_events++;

}

int reglamentIsCompleted(Info info) {

	int is_current_amount_time = (info.latest_time - info.earliest_time >= MIN_TIME_INTERVAL);
	int is_current_amount_messages = (info.count_messages >= SIZE_BUFFER);
	int is_current_fullness = ((float)info.count_events / SIZE_BUFFER * 100 >= MIN_FULLNESS);

	int is_success = is_current_amount_time + is_current_amount_messages + is_current_fullness >= 2;

	return is_success;
}

int deleteDuplicates(Event* buffer, Event* clean, int count_events, Info* info) { // ВОЗВРАЩАЕТ КОЛИЧЕСТВО УНИКАЛЬНЫХ СОБЫТИЙ

	int clean_i = 0;
	for (int i = 0; i < count_events; i++) {

		int event_in_clean = 0;

		for (int j = 0; j < clean_i; j++) {

			int is_duplicate =
				buffer[i].node == clean[j].node
				&& buffer[i].calls == clean[j].calls
				&& buffer[i].errors == clean[j].errors;

			event_in_clean = event_in_clean || is_duplicate;

			if (event_in_clean) {
				info->count_duplicates++;
				break;
			}
		}

		if (event_in_clean) continue;

		clean[clean_i++] = buffer[i];
	};

	return clean_i;
}

int searchEvent(Event* event_list, Event* found_event, int node) { // ВОЗВРАЩАЕТ КОЛИЧЕСТВО УНИКАЛЬНЫХ СОБЫТИЙ

	for (int i = 0; i < SIZE_BUFFER; i++) {
		if (event_list[i].node == node) {
			*found_event = event_list[i];
			return 1;
		}
	}
	return 0;
}

void sortBuffer(Event* event_list, int size) {

	for (int i = 0; i < size; i++) {

		for (int j = 0; j < size - 1 - i; j++) {

			if (event_list[j].node < event_list[j + 1].node) continue;

			if (event_list[j].node > event_list[j + 1].node) {

				Event intermediate = event_list[j + 1];
				event_list[j + 1] = event_list[j];
				event_list[j] = intermediate;

				continue;
			}

			int sum_time_first_event = event_list[j].h * 60 + event_list[j].m;
			int sum_time_second_event = event_list[j + 1].h * 60 + event_list[j + 1].m;

			if (sum_time_first_event > sum_time_second_event) {

				Event intermediate = event_list[j + 1];
				event_list[j + 1] = event_list[j];
				event_list[j] = intermediate;
			}
		}
	}
}

int writeToArchive(Event* sort_buffer, int count_unique, Info* info) { // ВОЗВРАЩАЕТ СТАТУС ЗАПИСИ

	FILE* archive = fopen("archive.txt", "a");

	if (archive == NULL) {
		return 0;
	}

	for (int i = 0; i < count_unique; i++) {

		fprintf(archive, "%02d:%02d %d %d %d\n", sort_buffer[i].h, sort_buffer[i].m, sort_buffer[i].node, sort_buffer[i].calls, sort_buffer[i].errors);

		info->count_archived_events++;
	}
	fclose(archive);

	return 1;
}

void reset(Event* buffer, Info* info, FILE* file) {

	memset(buffer, 0, sizeof(Event) * SIZE_BUFFER);
	info->earliest_time = 0;
	info->latest_time = 0;
	info->count_events = 0;
	info->count_messages = 0;
	info->count_duplicates = 0;
	info->count_archived_events = 0;
	info->count_unique = 0;
}
```

---

## 4. Результат работы программы

### Входные данные (`input.txt`):
```text
11:00 1 1 1
11:11 3 1 1
11:11 3 1 1
11:15 2 2 1
11:20 3 5 1
11:25 2 4 1
11:30 1 6 1
11:35 2 3 1
11:40 4 1 2
11:45 5 2 3
11:50 1 1 1
11:55 3 3 3
12:00 2 2 2
12:05 4 4 4
12:10 1 2 3
12:11 3 1 1
12:15 5 5 5
12:20 2 2 1
12:25 3 5 1
12:30 1 6 1
12:35 2 3 1
12:40 6 1 1
12:45 4 1 2
12:50 2 3 1
12:55 5 2 3
13:00 1 1 1
13:05 3 3 3
13:10 2 2 2
13:15 4 4 4
13:20 1 2 3
13:25 3 1 1
13:30 5 5 5
13:35 2 2 1
13:40 3 5 1
13:45 1 6 1
13:50 2 3 1
13:55 6 1 1
14:00 4 1 2
14:05 5 2 3
14:10 1 1 1
14:15 3 3 3
14:20 2 2 2
14:25 4 4 4
14:30 1 2 3
14:35 3 1 1
14:40 5 5 5
14:45 2 2 1
14:50 3 5 1
14:55 1 6 1
15:00 2 3 1
15:05 6 1 1
15:10 4 1 2
15:15 5 2 3
15:20 1 1 1
15:25 3 3 3
15:30 2 2 2
15:35 4 4 4
15:40 1 2 3
15:45 3 1 1
15:50 5 5 5
15:55 2 2 1
16:00 3 5 1
16:05 1 6 1
16:10 2 3 1
16:15 6 1 1
16:20 4 1 2
16:25 5 2 3
16:30 1 1 1
16:35 3 3 3
16:40 2 2 2
16:45 4 4 4
16:50 1 2 3
16:55 3 1 1
17:00 5 5 5
17:05 2 2 1
17:10 3 5 1
17:15 1 6 1
17:20 2 3 1
17:25 6 1 1
17:30 4 1 2
17:35 5 2 3
17:40 1 1 1
17:45 3 3 3
17:50 2 2 2
17:55 4 4 4
18:00 1 2 3
18:05 3 1 1
18:10 5 5 5
18:15 2 2 1
18:20 3 5 1
18:25 1 6 1
18:30 2 3 1
18:35 6 1 1
18:40 4 1 2
18:45 5 2 3
18:50 1 1 1
18:55 3 3 3
19:00 2 2 2
19:05 4 4 4
19:10 1 2 3
19:15 3 1 1
19:20 5 5 5
19:25 2 2 1
19:30 3 5 1
```

### Содержимое выходного архива (`archive.txt`):
```text
11:00 1 1 1
11:30 1 6 1
12:10 1 2 3
11:15 2 2 1
11:25 2 4 1
11:35 2 3 1
12:00 2 2 2
11:11 3 1 1
11:20 3 5 1
11:55 3 3 3
11:40 4 1 2
12:05 4 4 4
11:45 5 2 3
12:15 5 5 5
12:40 6 1 1

```

### Вывод в консоль:
```text
Вариант 44
===========================================
======  ПРОГРАММА АРХИВАЦИИ ЗАПИСЕЙ  ======
===========================================

Введите узел, первое событие с которым хотите найти: 3
Первый элемент с заданным узлом: 11:11 3 1 1

Производится сортировка данных буфера...

Записи успешно попали в архив!

Количество записанных в буфер событий: 70
Количество отброшенных дубликатов: 55
Количество записанных в архив событий: 15
C:\Users\User\source\repos\KP\x64\Debug\course-project.exe (процесс 8844) завершил работу с кодом 0 (0x0).
Нажмите любую клавишу, чтобы закрыть это окно:
```
---

## 6. Информация о разработчике

- **ФИО:** Терентьев Максим
- **Группа:** бТИИ-262
- **Дисциплина:** Программирование на языке C / Курсовая работа (Вариант 44)
