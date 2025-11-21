#include <stdio.h>
#include <pthread.h>
#include <stdlib.h>
#include <unistd.h>

#define NUM_HANDLER_THREADS 3

/* ------------------------------------
   Глобальные переменные и структуры
------------------------------------- */

pthread_mutex_t queue_mutex;
pthread_mutex_t cond_mutex;
pthread_cond_t got_request = PTHREAD_COND_INITIALIZER;

int num_requests = 0;

struct request {
    int number;
    struct request* next;
};

struct request* requests = NULL;
struct request* last_request = NULL;

/* ------------------------------------
   Инициализация рекурсивных мьютексов
------------------------------------- */
void init_mutexes()
{
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE_NP);

    pthread_mutex_init(&queue_mutex, &attr);
    pthread_mutex_init(&cond_mutex, &attr);

    pthread_mutexattr_destroy(&attr);
}

/* ------------------------------------
   Добавление запроса в очередь
------------------------------------- */
void add_request(int request_num)
{
    struct request* a_request = malloc(sizeof(struct request));

    if (!a_request) {
        fprintf(stderr, "add_request: out of memory\n");
        exit(1);
    }

    a_request->number = request_num;
    a_request->next = NULL;

    pthread_mutex_lock(&queue_mutex);

    if (num_requests == 0) {
        requests = a_request;
        last_request = a_request;
    } else {
        last_request->next = a_request;
        last_request = a_request;
    }
    num_requests++;

    pthread_mutex_unlock(&queue_mutex);

    pthread_mutex_lock(&cond_mutex);
    pthread_cond_signal(&got_request);
    pthread_mutex_unlock(&cond_mutex);
}

/* ------------------------------------
   Извлечение запроса
------------------------------------- */
struct request* get_request()
{
    struct request* a_request = NULL;

    pthread_mutex_lock(&queue_mutex);

    if (num_requests > 0) {
        a_request = requests;
        requests = a_request->next;

        if (requests == NULL)
            last_request = NULL;

        num_requests--;
    }

    pthread_mutex_unlock(&queue_mutex);

    return a_request;
}

/* ------------------------------------
   Обработка одного запроса
------------------------------------- */
void handle_request(struct request* req, int thread_id)
{
    if (req) {
        printf("Thread %d handled request %d\n",
               thread_id, req->number);
        fflush(stdout);
    }
}

/* ------------------------------------
   Цикл обработки запросов
------------------------------------- */
void* handle_requests_loop(void* arg)
{
    int thread_id = *(int*)arg;
    struct request* req;

    pthread_mutex_lock(&cond_mutex);

    while (1)
    {
        while (num_requests == 0)
            pthread_cond_wait(&got_request, &cond_mutex);

        pthread_mutex_unlock(&cond_mutex);

        req = get_request();
        if (req) {
            handle_request(req, thread_id);
            free(req);
        }

        pthread_mutex_lock(&cond_mutex);
    }
}

/* ------------------------------------
   MAIN
------------------------------------- */
int main()
{
    init_mutexes();

    pthread_t threads[NUM_HANDLER_THREADS];
    int ids[NUM_HANDLER_THREADS];

    for (int i = 0; i < NUM_HANDLER_THREADS; i++) {
        ids[i] = i + 1;
        pthread_create(&threads[i], NULL,
                       handle_requests_loop, &ids[i]);
    }

    sleep(2);

    for (int i = 0; i < 50; i++) {
        add_request(i);
        if (rand() > 3 * (RAND_MAX / 4)) {
            struct timespec t = {0, 10};
            nanosleep(&t, NULL);
        }
    }

    sleep(2);
    printf("All requests processed.\n");

    return 0;
}

