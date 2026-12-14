#include <stdio.h>
#include <locale.h>
#include <string.h>

#define SIZE_BUFFER 5
#define MIN_TIME_INTERVAL 30
#define MIN_FULLNESS 70
typedef struct {

	int h;
	int m;
	int node;
	int calls;
	int errors;

} Event;

typedef struct {

	int status_exit;
	int earliest_time;
	int latest_time;
	int count_events; // Количество попавших в буфер записей
	int count_duplicates;
	int count_archived_events;
	int count_messages; // Количество попыток сделать запись

} Info;

int initialization();
Event createEvent();
int isValidEvent(Event event, Info info);
int bufferIsFull(Info info);
void updateInfo(Event event, Info *info);
int reglamentIsCompleted(Info info);
int deleteDuplicates(Event *buffer, Event *clean, int count_events, Info *info);
int writeToArchive(Event *clean_buffer, int count_strings, Info *info);
void choiceAction(Event *event_list);
void reset(Event *buffer, Info *info);
Event searchEvent(Event *event_list);
void sortArchive(Event *event_list);

int main() {

	setlocale(LC_ALL, ".UTF-8");

	initialization();

	return 0;
}

int initialization() {

	Event buffer[SIZE_BUFFER];
	Event clean_buffer[SIZE_BUFFER];
	Info info = { 0, 0, 0, 0, 0, 0, 0 };

	puts("===========================================");
	puts("======  ПРОГРАММА АРХИВАЦИИ ЗАПИСЕЙ  ======");
	puts("===========================================");

	while (!info.status_exit) {

		Event event = createEvent();
		info.count_messages++;

		if (!isValidEvent(event, info)) continue;

		if (bufferIsFull(info)) {

			puts("Буфер переполнен, начните заполнение сначала");

			reset(buffer, &info);
			continue;
		}

		buffer[info.count_events] = event;
		updateInfo(event, &info);

		puts("Запись успешно попала в буфер!");

		if (!reglamentIsCompleted(info)) continue;
		int count_strings = deleteDuplicates(buffer, clean_buffer, info.count_events, &info);

		writeToArchive(clean_buffer, count_strings, &info);
	};

	return 0;
}

Event createEvent() {

	Event event;

	printf("Введите запись: ");
	scanf(" %d:%d %d %d %d", &event.h, &event.m, &event.node, &event.calls, &event.errors);

	return event;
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

void updateInfo(Event event, Info *info) {

	if (info->count_events == 0) info->earliest_time = event.h * 60 + event.m;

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

int deleteDuplicates(Event *buffer, Event *clean, int count_events, Info *info) {

	int clean_i = 0;

	for (int i = 0; i < count_events; i++) {

		int event_in_hash = 0;

		for (int j = 0; j < count_events; j++) {

			int is_duplicate =
				buffer[i].node == clean[j].node
				&& buffer[i].calls == clean[j].calls
				&& buffer[i].errors == clean[j].errors;

			event_in_hash = event_in_hash || is_duplicate;

			if (event_in_hash) {
				info->count_duplicates++;
				break;
			}
		}

		if (event_in_hash) continue;
		clean[clean_i++] = buffer[i];
	};

	return clean_i;
}

int writeToArchive(Event *clean_buffer, int count_strings, Info *info) {

	FILE* archive = fopen("archive.txt", "a");

	if (archive == NULL) {
		perror("Проблемы с архивом");
		info->status_exit = 1;
		return 0;
	}

	for (int i = 0; i < count_strings; i++) {

		fprintf(archive, "%02d:%02d %d %d %d\n",
			clean_buffer[i].h,
			clean_buffer[i].m,
			clean_buffer[i].node,
			clean_buffer[i].calls,
			clean_buffer[i].errors);

		info->count_archived_events++;
	}
	fclose(archive);


	puts("Записи успешно попали в архив!");

	return 1;
}

void reset(Event *buffer, Info *info) {

	memset(buffer, 0, sizeof buffer);
	info->earliest_time = 0;
	info->latest_time = 0;
	info->count_events = 0;
	info->count_duplicates = 0;
	info->count_archived_events = 0;
	info->count_messages = 0;
	
	puts("Данные сбросились для нового заполнения буфера");
}

Event searchEvent(Event *event_list) {
	int node;

	printf("Введите идентификатор узла: ");
	scanf(" %d", &node);

	for (int i = 0; i < SIZE_BUFFER; i++) {
		if (event_list[i].node == node) return event_list[i];
	}
	// ВЕРНУТЬ ОБРАБОТАННУЮ ОШИБКУ, ЕСЛИ ТАКОЙ ИВЕНТ БУДЕТ НЕ НАЙДЕН
}

// СДЕЛАТЬ СОРТИРОВКУ