/**
 * @file threadpool.h
 * @brief Public interface for the threadpool library.
 *
 * The threading module provides a fixed-size pool of worker threads that
 * execute queued tasks. Tasks are submitted as function/argument pairs and run
 * in FIFO order. The pool is built on top of the containers module's queue.
 *
 * Every function that can fail returns a threadpool_status_t value rather than
 * a bare integer so callers can distinguish the specific failure mode. See the
 * threadpool_status_t enumeration for the complete list of return codes.
 */

#ifndef THREADPOOL_H
#define THREADPOOL_H
#include <stdint.h>
#include <pthread.h>
#include <semaphore.h>
#include "../../containers/include/containers.h"

/**
 * @brief Status codes returned by the threading module.
 *
 * All threadpool functions report their outcome using these codes. A value of
 * THREADPOOL_STATUS_OK (0) indicates success; any other value indicates failure
 * and identifies the reason the operation could not be completed.
 */
typedef enum threadpool_status
{
    THREADPOOL_STATUS_OK = 0,                  /**< Operation completed successfully. */
    THREADPOOL_STATUS_ERROR_INVALID_ARGUMENT = -1, /**< A required argument was NULL or otherwise invalid. */
    THREADPOOL_STATUS_ERROR_ALLOCATION = -2,   /**< A memory allocation failed. */
    THREADPOOL_STATUS_ERROR_MUTEX_INIT = -3,   /**< Initializing the pool mutex failed. */
    THREADPOOL_STATUS_ERROR_SEMAPHORE_INIT = -4, /**< Initializing the task semaphore failed. */
    THREADPOOL_STATUS_ERROR_THREAD_CREATE = -5,  /**< Creating a worker thread failed. */
    THREADPOOL_STATUS_ERROR_QUEUE = -6,        /**< An underlying queue operation failed. */
    THREADPOOL_STATUS_ERROR_SHUTDOWN = -7      /**< The pool is shutting down and cannot accept tasks. */
} threadpool_status_t;

/**
 * @brief A unit of work submitted to the threadpool.
 */
typedef struct task
{
    void (*func)(void * p_args); /**< Function to execute. */
    void * p_args;               /**< Argument passed to the function. */
} task_t;

/**
 * @brief Threadpool instance.
 *
 * The internal fields are owned by the module and must only be manipulated
 * through the public functions.
 */
typedef struct threadpool
{
    pthread_t * p_threads;  /**< Array of worker thread handles. */
    uint32_t thread_count;  /**< Number of worker threads. */
    queue_t * p_task_queue; /**< Queue of pending tasks. */
    pthread_mutex_t lock;   /**< Serializes access to the pool state. */
    sem_t task_counter;     /**< Counts the number of pending tasks. */
    int8_t shutdown;        /**< Non-zero when the pool is shutting down. */
} threadpool_t;

/**
 * @brief Initializes a threadpool with the specified number of threads.
 *
 * @param pp_pool Pointer to the pointer of the threadpool to be initialized.
 *                The pointed-to pointer must be NULL on entry.
 * @param thread_count Number of threads to create in the threadpool. Must be
 *                     greater than zero.
 * @return threadpool_status_t THREADPOOL_STATUS_OK on success, or a specific
 *         error code describing the failure.
 */
threadpool_status_t threadpool_init(threadpool_t ** pp_pool, const uint32_t thread_count);

/**
 * @brief Adds a task to the threadpool.
 *
 * The task takes ownership of neither @p func nor @p p_args; the caller must
 * keep both valid until the task has finished executing.
 *
 * @param p_pool Pointer to the threadpool.
 * @param func Function pointer representing the task to be executed.
 * @param p_args Pointer to the arguments to be passed to the task function.
 * @return threadpool_status_t THREADPOOL_STATUS_OK on success, or a specific
 *         error code describing the failure.
 */
threadpool_status_t threadpool_add_task(threadpool_t * p_pool, void (*func)(void *), void * p_args);

/**
 * @brief Destroys the threadpool and releases all associated resources,
 * including all pending tasks.
 *
 * After this call the handle is set to NULL and must not be used again.
 *
 * @param pp_pool Pointer to the pointer of the threadpool to be destroyed.
 * @return threadpool_status_t THREADPOOL_STATUS_OK on success, or
 *         THREADPOOL_STATUS_ERROR_INVALID_ARGUMENT if @p pp_pool is NULL or
 *         *pp_pool is NULL.
 */
threadpool_status_t threadpool_destroy(threadpool_t ** pp_pool);

#endif
