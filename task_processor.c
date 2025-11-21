#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define MAX_TASKS 100

int tasks[MAX_TASKS];
int num_tasks = 0;

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cond_var = PTHREAD_COND_INITIALIZER;

// -------------------------------
// Поток-генератор задач
// -------------------------------
void* producer(void* arg)
{
    int id = *(int*)arg;

    while (1)
    {
        sleep(rand() % 3 + 1);   // генерация в случайные моменты

        pthread_mutex_lock(&mutex);

        tasks[num_tasks] = rand() % 1000;  
        num_tasks++;

        printf("[Producer %d] Добавлена задача. Всего: %d\n", id, num_tasks);

        pthread_cond_signal(&cond_var);  // пробуждение обработчика
        pthread_mutex_unlock(&mutex);
    }
    return NULL;
}

// -------------------------------
// Поток-обработчик задач
// -------------------------------
void* consumer(void* arg)
{
    while (1)
    {
        pthread_mutex_lock(&mutex);

        // если задач нет — ждем
        while (num_tasks == 0)
        {
            printf("[Consumer] Нет задач. Жду...\n");
            pthread_cond_wait(&cond_var, &mutex);
        }

        // получили задачу
        int task = tasks[num_tasks - 1];
        num_tasks--;

        pthread_mutex_unlock(&mutex);

        // обработка вне критической секции
        printf("[Consumer] Обрабатываю задачу: %d\n", task);
        sleep(1);
    }
    return NULL;
}

int main()
{
    pthread_t prod1, prod2, cons;

    int id1 = 1;
    int id2 = 2;

    pthread_create(&cons, NULL, consumer, NULL);
    pthread_create(&prod1, NULL, producer, &id1);
    pthread_create(&prod2, NULL, producer, &id2);

    pthread_join(cons, NULL);
    pthread_join(prod1, NULL);
    pthread_join(prod2, NULL);

    return 0;
}




