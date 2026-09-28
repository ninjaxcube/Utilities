
/**
 * @file threadpool.h
 * @brief Provides basic threadpool functionality.
 */

#ifndef THREADPOOL_H
#define THREADPOOL_H
#include <stdint.h>
#include <pthread.h>
#include <semaphore.h>
#include "../../containers/include/containers.h"

typedef struct task
{
    void (*func)(void * p_args);
    void * p_args;
} task_t;

typedef struct threadpool
{
    pthread_t * p_threads;
    uint32_t thread_count;
    queue_t * p_task_queue;
    pthread_mutex_t lock;
    sem_t task_counter;
    int8_t shutdown;
} threadpool_t;

/** 
 * @brief Initializes a threadpool with the specified number of threads.
 * @param pp_pool Pointer to the pointer of the threadpool to be initialized.
 * @param thread_count Number of threads to create in the threadpool.
 * @return int8_t Status code indicating success or failure.
 */
int8_t threadpool_init(threadpool_t ** pp_pool, const uint32_t thread_count);

/**
 * @brief Adds a task to the threadpool.
 * @param p_pool Pointer to the threadpool.
 * @param func Function pointer representing the task to be executed.
 * @param p_args Pointer to the arguments to be passed to the task function.
 * @return int8_t Status code indicating success or failure.
 */
int8_t threadpool_add_task(threadpool_t * p_pool, void (*func)(void *), void * p_args);

/**
 * @brief Destroys the threadpool and releases all associated resources,
 * including all pending tasks.
 * @param pp_pool Pointer to the pointer of the threadpool to be destroyed.
 * @return int8_t Status code indicating success or failure.
 */
int8_t threadpool_destroy(threadpool_t ** pp_pool);

#endif 