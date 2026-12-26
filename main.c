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
void updateInfo(Event event, Info *info);
int reglamentIsCompleted(Info info);
int deleteDuplicates(Event *buffer, Event *clean, int count_events, Info *info);
int searchEvent(Event *event_list, Event *found_event, int node);
void sortBuffer(Event *event_list, int size);
int writeToArchive(Event *sort_buffer, int count_unique, Info *info);
void reset(Event *buffer, Info *info, FILE* file);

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

		info.count_unique = deleteDuplicates(buffer, clean_buffer, info.count_events, &info); // <-- ВОЗВРАЩАЕТ КОЛ-ВО УНИКАЛЬНЫХ СОБЫТИЙ

		// ПОИСК ПЕРВОГО СОБЫТИЯ
		int node;

		printf("Введите узел, первое событие с которым хотите найти: ");
		scanf(" %d", &node);

		Event found_event;

		int is_event_found = searchEvent(clean_buffer, &found_event, node); // <-- ВОЗВРАЩАЕТ 1, ЕСЛИ ЭЛЕМЕНТ НАЙДЕН

		if (!is_event_found) puts("События с данным узлом не существует\n");

		else printf("Первый элемент с заданным узлом: %02d:%02d %d %d %d\n\n", found_event.h, found_event.m, found_event.node, found_event.calls, found_event.errors);

		// СОРТИРОВКА СОБЫТИЙ
		puts("Производится сортировка данных буфера...\n");

		sortBuffer(clean_buffer, info.count_unique); // <-- МУТИРУЮЩАЯ ФУНКЦИЯ

		Event *sort_buffer = clean_buffer;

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

	int count_fields = fscanf(file, " %d:%d %d %d %d", &event_ptr->h, &event_ptr->m, &event_ptr->node, &event_ptr->calls, &event_ptr->errors);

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

void updateInfo(Event event, Info *info) {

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

int deleteDuplicates(Event *buffer, Event *clean, int count_events, Info *info) { // ВОЗВРАЩАЕТ КОЛИЧЕСТВО УНИКАЛЬНЫХ СОБЫТИЙ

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

int searchEvent(Event *event_list, Event *found_event, int node) { // ВОЗВРАЩАЕТ КОЛИЧЕСТВО УНИКАЛЬНЫХ СОБЫТИЙ

	for (int i = 0; i < SIZE_BUFFER; i++) {
		if (event_list[i].node == node) {
			*found_event = event_list[i];
			return 1;
		}
	}
	return 0;
}

void sortBuffer(Event *event_list, int size) {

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

int writeToArchive(Event *sort_buffer, int count_unique, Info *info) { // ВОЗВРАЩАЕТ СТАТУС ЗАПИСИ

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

void reset(Event *buffer, Info *info, FILE* file) {

	memset(buffer, 0, sizeof(Event)*SIZE_BUFFER);
	info->earliest_time = 0;
	info->latest_time = 0;
	info->count_events = 0;
	info->count_messages = 0;
	info->count_duplicates = 0;
	info->count_archived_events = 0;
	info->count_unique = 0;
}
