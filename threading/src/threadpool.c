
#include <stdlib.h>
#include "../include/threadpool.h"

static void * worker_thread(void * arg)
{
    threadpool_t * p_pool = (threadpool_t *)arg;
    
    while (1)
    {
        task_t * p_task = NULL;
        sem_wait(&p_pool->task_counter);

        pthread_mutex_lock(&p_pool->lock);

        if (p_pool->shutdown)
        {
            pthread_mutex_unlock(&p_pool->lock);
            pthread_exit(NULL);
        }

        if (0 != queue_dequeue(p_pool->p_task_queue, &p_task))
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
    *pp_pool = (threadpool_t *)malloc(sizeof(threadpool_t));
    threadpool_t * p_pool = *pp_pool;

    if (NULL == p_pool)
    {
        result = -1;
        goto cleanup;
    }

    p_pool->thread_count = thread_count;
    p_pool->shutdown = 0;
    pthread_mutex_init(&p_pool->lock, NULL);
    sem_init(&p_pool->task_counter, 0, 0);

    p_pool->p_threads = (pthread_t *)malloc(sizeof(pthread_t) * thread_count);

    if (NULL == p_pool->p_threads)
    {
        result = -1;
        goto cleanup;
    }

    p_pool->p_task_queue = (queue_t *)malloc(sizeof(queue_t));

    if (NULL == p_pool->p_task_queue)
    {
        result = -1;
        goto cleanup;
    }

    if (0 != queue_init(p_pool->p_task_queue))
    {
        result = -1;
        goto cleanup;
    }

    for (uint32_t i = 0; i < thread_count; ++i)
    {
        pthread_create(&p_pool->p_threads[i], NULL, worker_thread,
        (void *)p_pool);
    }

    //alloc: pool, threads, task queue
    return result;

    cleanup:
        if (NULL != p_pool->p_task_queue)
        {
            free(p_pool->p_task_queue);
        }

        if (NULL != p_pool->p_threads)
        {
            free(p_pool->p_threads);
        }

        if (NULL != p_pool)
        {
            free(p_pool);
        }
        return result;
}

int8_t threadpool_add_task(threadpool_t * p_pool, void (*func)(void *), void * p_args)
{
    if (NULL == p_pool || NULL == func)
    {
        return -1;
    }

    task_t * p_new_task = (task_t *)malloc(sizeof(task_t));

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

    pthread_mutex_unlock(&p_pool->lock);

    sem_post(&p_pool->task_counter);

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
    free(p_pool);
    *pp_pool = NULL;

    return 0;
}