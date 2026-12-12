
#include <stdlib.h>
#include <errno.h>
#include "../include/threadpool.h"

static void * worker_thread(void * arg)
{
    threadpool_t * p_pool = (threadpool_t *)arg;
    
    while (1)
    {
        task_t * p_task = NULL;
        int sem_result = 0;

        do
        {
            sem_result = sem_wait(&p_pool->task_counter);
        } while (0 != sem_result && EINTR == errno);

        if (0 != sem_result)
        {
            pthread_exit(NULL);
        }

        pthread_mutex_lock(&p_pool->lock);

        if (p_pool->shutdown)
        {
            pthread_mutex_unlock(&p_pool->lock);
            pthread_exit(NULL);
        }

        if (0 != queue_dequeue(p_pool->p_task_queue, (void **)&p_task))
        {
            pthread_mutex_unlock(&p_pool->lock);
            pthread_exit(NULL);
        }

        pthread_mutex_unlock(&p_pool->lock);

        p_task->func(p_task->p_args);
        free(p_task);
    }
    return NULL;
}

int8_t threadpool_init(threadpool_t ** pp_pool, const uint32_t thread_count)
{
    int8_t result = 0;

    if (NULL == pp_pool || NULL != *pp_pool || 0 == thread_count)
    {
        return -1;
    }

    /* calloc zeroes p_threads / p_task_queue so cleanup can free them safely */
    *pp_pool = (threadpool_t *)calloc(1, sizeof(threadpool_t));
    threadpool_t * p_pool = *pp_pool;

    if (NULL == p_pool)
    {
        return -1;
    }

    p_pool->thread_count = thread_count;

    if (0 != pthread_mutex_init(&p_pool->lock, NULL))
    {
        result = -1;
        goto cleanup;
    }

    if (0 != sem_init(&p_pool->task_counter, 0, 0))
    {
        result = -1;
        goto cleanup_mutex;
    }

    p_pool->p_threads = (pthread_t *)calloc(1, sizeof(pthread_t) * thread_count);

    if (NULL == p_pool->p_threads)
    {
        result = -1;
        goto cleanup_sem;
    }

    p_pool->p_task_queue = (queue_t *)calloc(1, sizeof(queue_t));

    if (NULL == p_pool->p_task_queue)
    {
        result = -1;
        goto cleanup_sem;
    }

    if (0 != queue_init(p_pool->p_task_queue))
    {
        result = -1;
        goto cleanup_queue;
    }

    uint32_t created = 0;
    for (uint32_t i = 0; i < thread_count; ++i)
    {
        if (0 != pthread_create(&p_pool->p_threads[i], NULL, worker_thread, (void *)p_pool))
        {
            result = -1;
            break;
        }
        ++created;
    }

    if (0 != result)
    {
        /* wake and join any threads created before the failure, then tear down */
        pthread_mutex_lock(&p_pool->lock);
        p_pool->shutdown = 1;
        pthread_mutex_unlock(&p_pool->lock);

        for (uint32_t i = 0; i < created; ++i)
        {
            sem_post(&p_pool->task_counter);
        }

        for (uint32_t i = 0; i < created; ++i)
        {
            pthread_join(p_pool->p_threads[i], NULL);
        }

        goto cleanup_queue;
    }

    return result;

    cleanup_queue:
        queue_destroy(&p_pool->p_task_queue);

    cleanup_sem:
        free(p_pool->p_threads);
        sem_destroy(&p_pool->task_counter);

    cleanup_mutex:
        pthread_mutex_destroy(&p_pool->lock);

    cleanup:
        free(p_pool);
        *pp_pool = NULL;
        return result;
}

int8_t threadpool_add_task(threadpool_t * p_pool, void (*func)(void *), void * p_args)
{
    if (NULL == p_pool || NULL == func)
    {
        return -1;
    }

    task_t * p_new_task = (task_t *)calloc(1, sizeof(task_t));

    if (NULL == p_new_task)
    {
        return -1;
    }

    p_new_task->func = func;
    p_new_task->p_args = p_args;

    pthread_mutex_lock(&p_pool->lock);

    if (0 != p_pool->shutdown)
    {
        pthread_mutex_unlock(&p_pool->lock);
        free(p_new_task);
        return -1;
    }

    if (0 != queue_enqueue(p_pool->p_task_queue, p_new_task))
    {
        pthread_mutex_unlock(&p_pool->lock);
        free(p_new_task);
        return -1;
    }

    /* post while still holding the lock so destroy can't free the pool first */
    sem_post(&p_pool->task_counter);

    pthread_mutex_unlock(&p_pool->lock);

    return 0;
}

int8_t threadpool_destroy(threadpool_t ** pp_pool)
{
    if (NULL == pp_pool || NULL == *pp_pool)
    {
        return -1;
    }

    threadpool_t * p_pool = *pp_pool;

    pthread_mutex_lock(&p_pool->lock);
    p_pool->shutdown = 1;
    pthread_mutex_unlock(&p_pool->lock);

    for (uint32_t i = 0; i < p_pool->thread_count; i++)
    {
        sem_post(&p_pool->task_counter);
    }

    for (uint32_t i = 0; i < p_pool->thread_count; i++)
    {
        pthread_join(p_pool->p_threads[i], NULL);
    }

    queue_destroy(&p_pool->p_task_queue);
    free(p_pool->p_threads);
    sem_destroy(&p_pool->task_counter);
    pthread_mutex_destroy(&p_pool->lock);
    free(p_pool);
    *pp_pool = NULL;

    return 0;
}