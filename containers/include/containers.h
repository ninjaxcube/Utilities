/**
 * @file containers.h
 * @brief Public interface for the containers library.
 *
 * The containers module provides a collection of general-purpose data
 * structures: singly linked lists, stacks, queues, and a chained hash table.
 * All containers store caller-provided `void *` pointers rather than copying
 * the pointed-to memory. The list, stack, and queue take ownership of each
 * pointer when it is pushed/enqueued and free it with free() when the
 * container is destroyed; the matching pop/dequeue operation transfers
 * ownership of the removed pointer back to the caller. The hash table likewise
 * takes ownership of the keys and values supplied to hashtable_insert() and
 * frees them when an entry is overwritten, deleted, or the table is destroyed.
 *
 * Every function that can fail returns a container_status_t value rather than
 * a bare integer so callers can distinguish the specific failure mode. See the
 * container_status_t enumeration for the complete list of return codes.
 */

#ifndef CONTAINERS_H
#define CONTAINERS_H
#include <stdint.h>

#define FNV_OFFSET 14695981039346656037ULL
#define FNV_PRIME 1099511628211ULL
#define INITIAL_HASHTABLE_CAPACITY 16

typedef struct buffer
{
    uint32_t buf_len;
    uint8_t * p_buffer;
} buffer_t;

/**
 * @brief Status codes returned by the containers module.
 *
 * All container functions report their outcome using these codes. A value of
 * CONTAINER_STATUS_OK (0) indicates success; any other value indicates failure
 * and identifies the reason the operation could not be completed.
 */
typedef enum container_status
{
    CONTAINER_STATUS_OK = 0,                  /**< Operation completed successfully. */
    CONTAINER_STATUS_ERROR_INVALID_ARGUMENT = -1, /**< A required argument was NULL or otherwise invalid. */
    CONTAINER_STATUS_ERROR_ALLOCATION = -2,   /**< A memory allocation failed. */
    CONTAINER_STATUS_ERROR_EMPTY = -3,        /**< The container is empty. */
    CONTAINER_STATUS_ERROR_NOT_FOUND = -4,    /**< The requested key or element was not found. */
    CONTAINER_STATUS_ERROR_OVERFLOW = -5      /**< A capacity or arithmetic overflow occurred. */
} container_status_t;

/**
 * @brief Hash function type definition.
 *
 * @param p_key Pointer to the key to be hashed.
 * @return uint64_t The resulting hash value.
 */
typedef uint64_t (*hash_function_t)(const void * p_key);

/**
 * @brief Comparison function type definition.
 *
 * Compares two keys for equality. The implementation must return 0 when the
 * keys are considered equal and any non-zero value otherwise.
 *
 * @param p_key1 Pointer to the first key to compare.
 * @param p_key2 Pointer to the second key to compare.
 * @return int64_t 0 if the keys are equal, non-zero otherwise.
 */
typedef int64_t (*compare_function_t)(const void * p_key1, const void * p_key2);

/**
 * @brief Singly linked list node.
 */
typedef struct node
{
    struct node * p_next; /**< Pointer to the next node, or NULL. */
    void * p_data;        /**< Pointer to the stored data. */
} node_t;

/**
 * @brief Doubly-ended singly linked list container.
 */
typedef struct list
{
    struct node * p_head; /**< Pointer to the first node, or NULL when empty. */
    struct node * p_tail; /**< Pointer to the last node, or NULL when empty. */
    uint32_t size;        /**< Number of elements currently stored. */
} list_t;

/**
 * @brief LIFO stack container implemented with a linked list.
 */
typedef struct stack
{
    struct node * p_top; /**< Pointer to the top node, or NULL when empty. */
    uint32_t size;       /**< Number of elements currently stored. */
} stack_t;

/**
 * @brief FIFO queue container implemented with a linked list.
 */
typedef struct queue
{
    struct node * p_head; /**< Pointer to the front node, or NULL when empty. */
    struct node * p_tail; /**< Pointer to the back node, or NULL when empty. */
    uint32_t size;        /**< Number of elements currently stored. */
} queue_t;

/**
 * @brief A single entry in one of the hash table's chained buckets.
 */
typedef struct hashtable_entry
{
    void * p_key;                    /**< Pointer to the owned key. */
    void * p_value;                  /**< Pointer to the owned value. */
    struct hashtable_entry * p_next; /**< Next entry in the same bucket chain. */
} hashtable_entry_t;

/**
 * @brief Chained hash table container.
 */
typedef struct hashtable
{
    hashtable_entry_t ** pp_buckets;      /**< Array of bucket chain heads. */
    uint32_t capacity;                    /**< Number of buckets currently allocated. */
    uint32_t size;                        /**< Number of key-value pairs stored. */
    hash_function_t hash_function;        /**< Function used to hash keys. */
    compare_function_t compare_function;  /**< Function used to compare keys. */
} hashtable_t;

/**
 * @brief Initializes a pre-allocated list structure.
 *
 * @param p_list Pointer to the list to be initialized.
 * @return container_status_t CONTAINER_STATUS_OK on success, or
 *         CONTAINER_STATUS_ERROR_INVALID_ARGUMENT if @p p_list is NULL.
 */
container_status_t list_init(list_t * p_list);

/**
 * @brief Appends a node to the back of the list.
 *
 * Ownership of @p p_data is transferred to the list. The pointer is stored
 * as-is and is freed by list_destroy(); the caller must not free it while the
 * list still holds it.
 *
 * @param p_list Pointer to the list to which data will be pushed.
 * @param p_data Pointer to the data to be added to the list. Ownership passes
 *               to the list.
 * @return container_status_t CONTAINER_STATUS_OK on success,
 *         CONTAINER_STATUS_ERROR_INVALID_ARGUMENT if @p p_list or @p p_data is
 *         NULL, or CONTAINER_STATUS_ERROR_ALLOCATION if the new node could not
 *         be allocated.
 */
container_status_t list_push_back(list_t * p_list, void * p_data);

/**
 * @brief Appends a node to the front of the list.
 *
 * Ownership of @p p_data is transferred to the list. The pointer is stored
 * as-is and is freed by list_destroy(); the caller must not free it while the
 * list still holds it.
 *
 * @param p_list Pointer to the list to which data will be pushed.
 * @param p_data Pointer to the data to be added to the list. Ownership passes
 *               to the list.
 * @return container_status_t CONTAINER_STATUS_OK on success,
 *         CONTAINER_STATUS_ERROR_INVALID_ARGUMENT if @p p_list or @p p_data is
 *         NULL, or CONTAINER_STATUS_ERROR_ALLOCATION if the new node could not
 *         be allocated.
 */
container_status_t list_push_front(list_t * p_list, void * p_data);

/**
 * @brief Removes a node from the back of the list.
 *
 * The node itself is freed and ownership of its data pointer is transferred
 * back to the caller through @p p_data. The caller becomes responsible for
 * freeing that pointer.
 *
 * @param p_list Pointer to the list from which data will be popped.
 * @param p_data Address of a `void *` that receives the removed data pointer.
 * @return container_status_t CONTAINER_STATUS_OK on success,
 *         CONTAINER_STATUS_ERROR_INVALID_ARGUMENT if @p p_list or @p p_data is
 *         NULL, or CONTAINER_STATUS_ERROR_EMPTY if the list is empty.
 */
container_status_t list_pop_back(list_t * p_list, void ** p_data);

/**
 * @brief Removes a node from the front of the list.
 *
 * The node itself is freed and ownership of its data pointer is transferred
 * back to the caller through @p p_data. The caller becomes responsible for
 * freeing that pointer.
 *
 * @param p_list Pointer to the list from which data will be popped.
 * @param p_data Address of a `void *` that receives the removed data pointer.
 * @return container_status_t CONTAINER_STATUS_OK on success,
 *         CONTAINER_STATUS_ERROR_INVALID_ARGUMENT if @p p_list or @p p_data is
 *         NULL, or CONTAINER_STATUS_ERROR_EMPTY if the list is empty.
 */
container_status_t list_pop_front(list_t * p_list, void ** p_data);

/**
 * @brief Traverses the list and applies a callback function to each node's data.
 *
 * @param p_list Pointer to the list to be traversed.
 * @param callback Function pointer to be called for each node's data.
 * @return container_status_t CONTAINER_STATUS_OK on success, or
 *         CONTAINER_STATUS_ERROR_INVALID_ARGUMENT if @p p_list or @p callback
 *         is NULL.
 */
container_status_t list_traverse(list_t * p_list, void (*callback)(void * p_data));

/**
 * @brief Destroys the list and frees associated data.
 *
 * The list structure and all of its nodes are freed, and the data stored in
 * each node is also freed via free(). The caller must not use the list after
 * this call.
 *
 * @param pp_list Pointer to the pointer of the list to be destroyed. Set to
 *                NULL after destruction.
 */
void list_destroy(list_t ** pp_list);

/**
 * @brief Initializes a pre-allocated stack structure.
 *
 * @param p_stack Pointer to the stack to be initialized.
 * @return container_status_t CONTAINER_STATUS_OK on success, or
 *         CONTAINER_STATUS_ERROR_INVALID_ARGUMENT if @p p_stack is NULL.
 */
container_status_t stack_init(stack_t * p_stack);

/**
 * @brief Pushes a new element onto the stack.
 *
 * Ownership of @p p_data is transferred to the stack. The pointer is stored
 * as-is and is freed by stack_destroy(); the caller must not free it while the
 * stack still holds it.
 *
 * @param p_stack Pointer to the stack to which data will be pushed.
 * @param p_data Pointer to the data to be added to the stack. Ownership passes
 *               to the stack.
 * @return container_status_t CONTAINER_STATUS_OK on success,
 *         CONTAINER_STATUS_ERROR_INVALID_ARGUMENT if @p p_stack or @p p_data is
 *         NULL, or CONTAINER_STATUS_ERROR_ALLOCATION if the new node could not
 *         be allocated.
 */
container_status_t stack_push(stack_t * p_stack, void * p_data);

/**
 * @brief Pops the top element from the stack.
 *
 * The node itself is freed and ownership of its data pointer is transferred
 * back to the caller through @p p_data. The caller becomes responsible for
 * freeing that pointer.
 *
 * @param p_stack Pointer to the stack from which data will be popped.
 * @param p_data Address of a `void *` that receives the removed data pointer.
 * @return container_status_t CONTAINER_STATUS_OK on success,
 *         CONTAINER_STATUS_ERROR_INVALID_ARGUMENT if @p p_stack or @p p_data is
 *         NULL, or CONTAINER_STATUS_ERROR_EMPTY if the stack is empty.
 */
container_status_t stack_pop(stack_t * p_stack, void ** p_data);

/**
 * @brief Destroys the stack and frees associated data.
 *
 * The stack structure and all of its nodes are freed, and the data stored in
 * each node is also freed via free(). The caller must not use the stack after
 * this call.
 *
 * @param pp_stack Pointer to the pointer of the stack to be destroyed. Set to
 *                 NULL after destruction.
 */
void stack_destroy(stack_t ** pp_stack);

/**
 * @brief Initializes a pre-allocated queue structure.
 *
 * @param p_queue Pointer to the queue to be initialized.
 * @return container_status_t CONTAINER_STATUS_OK on success, or
 *         CONTAINER_STATUS_ERROR_INVALID_ARGUMENT if @p p_queue is NULL.
 */
container_status_t queue_init(queue_t * p_queue);

/**
 * @brief Enqueues a new element into the queue.
 *
 * Ownership of @p p_data is transferred to the queue. The pointer is stored
 * as-is and is freed by queue_destroy(); the caller must not free it while the
 * queue still holds it.
 *
 * @param p_queue Pointer to the queue to which data will be added.
 * @param p_data Pointer to the data to be added to the queue. Ownership passes
 *               to the queue.
 * @return container_status_t CONTAINER_STATUS_OK on success,
 *         CONTAINER_STATUS_ERROR_INVALID_ARGUMENT if @p p_queue or @p p_data is
 *         NULL, or CONTAINER_STATUS_ERROR_ALLOCATION if the new node could not
 *         be allocated.
 */
container_status_t queue_enqueue(queue_t * p_queue, void * p_data);

/**
 * @brief Dequeues an element from the queue, deletes node, retains data.
 *
 * The node itself is freed and ownership of its data pointer is transferred
 * back to the caller through @p p_data. The caller becomes responsible for
 * freeing that pointer.
 *
 * @param p_queue Pointer to the queue from which data will be removed.
 * @param p_data Address of a `void *` that receives the removed data pointer.
 * @return container_status_t CONTAINER_STATUS_OK on success,
 *         CONTAINER_STATUS_ERROR_INVALID_ARGUMENT if @p p_queue or @p p_data is
 *         NULL, or CONTAINER_STATUS_ERROR_EMPTY if the queue is empty.
 */
container_status_t queue_dequeue(queue_t * p_queue, void ** p_data);

/**
 * @brief Peeks at the front element of the queue without removing it.
 *
 * The returned pointer is borrowed: the queue retains ownership and will free
 * it in queue_destroy() unless it is first removed with queue_dequeue().
 *
 * @param p_queue Pointer to the queue to be peeked.
 * @return void* Pointer to the front element's data, or NULL if @p p_queue is
 *         NULL or the queue is empty.
 */
void * queue_peek(queue_t * p_queue);

/**
 * @brief Destroys the queue and frees associated data.
 *
 * The queue structure and all of its nodes are freed, and the data stored in
 * each node is also freed via free(). The caller must not use the queue after
 * this call.
 *
 * @param pp_queue Pointer to the pointer of the queue to be destroyed. Set to
 *                 NULL after destruction.
 */
void queue_destroy(queue_t ** pp_queue);

/**
 * @brief Initializes a hashtable with the specified hash and compare functions.
 *
 * @param pp_hashtable Pointer to the pointer of the hashtable to be
 *                     initialized. The pointed-to pointer must be NULL on
 *                     entry.
 * @param hash_func Function pointer to the hash function.
 * @param compare_func Function pointer to the compare function.
 * @return container_status_t CONTAINER_STATUS_OK on success,
 *         CONTAINER_STATUS_ERROR_INVALID_ARGUMENT if any argument is NULL, or
 *         CONTAINER_STATUS_ERROR_ALLOCATION if memory could not be allocated.
 */
container_status_t hashtable_init(hashtable_t ** pp_hashtable,
    hash_function_t hash_func, compare_function_t compare_func);

/**
 * @brief Inserts a key-value pair into the hashtable. Takes ownership of
 *        p_key and p_value; both are freed on delete/destroy. On an existing
 *        key, the previously stored key and value are freed.
 *
 * @param p_hashtable Pointer to the hashtable.
 * @param p_key Pointer to the key.
 * @param p_value Pointer to the value.
 * @return container_status_t CONTAINER_STATUS_OK on success,
 *         CONTAINER_STATUS_ERROR_INVALID_ARGUMENT if an argument is NULL,
 *         CONTAINER_STATUS_ERROR_ALLOCATION if memory could not be allocated,
 *         or CONTAINER_STATUS_ERROR_OVERFLOW if the table capacity overflowed.
 */
container_status_t hashtable_insert(hashtable_t * p_hashtable, void * p_key, void * p_value);

/**
 * @brief Searches for a key in the hashtable.
 *
 * @param p_hashtable Pointer to the hashtable.
 * @param p_key Pointer to the key to search for.
 * @param pp_value Double pointer to the location where the found value will be
 *                 stored.
 * @return container_status_t CONTAINER_STATUS_OK on success,
 *         CONTAINER_STATUS_ERROR_INVALID_ARGUMENT if an argument is NULL, or
 *         CONTAINER_STATUS_ERROR_NOT_FOUND if the key is not present.
 */
container_status_t hashtable_search(hashtable_t * p_hashtable, void * p_key, void ** pp_value);

/**
 * @brief Deletes a key-value pair from the hashtable. Frees the stored key
 *        and value.
 *
 * @param p_hashtable Pointer to the hashtable.
 * @param p_key Pointer to the key to be deleted.
 * @return container_status_t CONTAINER_STATUS_OK on success,
 *         CONTAINER_STATUS_ERROR_INVALID_ARGUMENT if an argument is NULL, or
 *         CONTAINER_STATUS_ERROR_NOT_FOUND if the key is not present.
 */
container_status_t hashtable_delete(hashtable_t * p_hashtable, void * p_key);

/**
 * @brief Destroys the hashtable, freeing all stored keys, values, buckets,
 *        and the structure itself.
 *
 * @param pp_hashtable Pointer to the pointer of the hashtable to be destroyed.
 *                     Set to NULL after destruction.
 * @return container_status_t CONTAINER_STATUS_OK on success, or
 *         CONTAINER_STATUS_ERROR_INVALID_ARGUMENT if @p pp_hashtable is NULL
 *         or *pp_hashtable is NULL.
 */
container_status_t hashtable_destroy(hashtable_t ** pp_hashtable);

/**
 * @brief FNV-1a hash function for null-terminated string keys.
 *
 * @param key Pointer to the null-terminated key string.
 * @return uint64_t Hash value.
 */
uint64_t hash_fnv1a(const void *key);

#endif
