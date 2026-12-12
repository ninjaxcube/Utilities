/**
 * @file containers.h
 * @brief Provides basic containers functionality.
 */

#ifndef CONTAINERS_H
#define CONTAINERS_H
#include <stdint.h>

#define FNV_OFFSET 14695981039346656037ULL
#define FNV_PRIME 1099511628211ULL
#define INITIAL_HASHTABLE_CAPACITY 16

/**
 * @brief Hash function type definition.
 * 
 * @param p_key Pointer to the key to be hashed.
 * @return uint64_t The resulting hash value.
 */
typedef uint64_t (*hash_function_t)(const void * p_key);
typedef int64_t (*compare_function_t)(const void * p_key1, const void * p_key2);


typedef struct node
{
    struct node * p_next;
    void * p_data;
} node_t;

typedef struct list
{
    struct node * p_head;
    struct node * p_tail;
    uint32_t size;
} list_t;

typedef struct stack
{
    struct node * p_top;
    uint32_t size;
} stack_t;

typedef struct queue
{
    struct node * p_head;
    struct node * p_tail;
    uint32_t size;
} queue_t;

typedef struct hashtable_entry
{
    void * p_key;
    void * p_value;
    struct hashtable_entry * p_next;
} hashtable_entry_t;

typedef struct hashtable
{
    hashtable_entry_t ** pp_buckets;
    uint32_t capacity;
    uint32_t size;
    hash_function_t hash_function;
    compare_function_t compare_function;
} hashtable_t;

/**
 * @brief Initializes a pre-allocated list structure.
 * 
 * @param p_list Pointer to the list to be initialized.
 * @return int8_t Status code indicating success or failure.
 */
int8_t list_init(list_t * p_list);

/**
 * @brief Appends a node to the back of the list.
 * @param p_list Pointer to the list to which data will be pushed.
 * @param p_data Pointer to the pre-allocated data to be added to the list.
 * @return int8_t Status code indicating success or failure.
 */
int8_t list_push_back(list_t * p_list, void * p_data);

/**
 * @brief Appends a node to the front of the list.
 * @param p_list Pointer to the list to which data will be pushed.
 * @param p_data Pointer to the pre-allocated data to be added to the list.
 * @return int8_t Status code indicating success or failure.
 */
int8_t list_push_front(list_t * p_list, void * p_data);


/**
 * @brief Removes a node from the back of the list.
 * @param p_list Pointer to the list from which data will be popped.
 * @param p_data Pointer to the pre-allocated data to store the removed element.
 * @return int8_t Status code indicating success or failure.
 */
int8_t list_pop_back(list_t * p_list, void ** p_data);

/**
 * @brief Removes a node from the front of the list.
 * @param p_list Pointer to the list from which data will be popped.
 * @param p_data Pointer to the pre-allocated data to store the removed element.
 * @return int8_t Status code indicating success or failure.
 */
int8_t list_pop_front(list_t * p_list, void ** p_data);

/**
 * @brief Traverses the list and applies a callback function to each node's data.
 * @param p_list Pointer to the list to be traversed.
 * @param callback Function pointer to be called for each node's data.
 * @return int8_t Status code indicating success or failure.
 */
int8_t list_traverse(list_t * p_list, void (*callback)(void * p_data));

/**
 * @brief Initializes a pre-allocated stack structure.
 * @param p_stack Pointer to the stack to be initialized.
 * @return int8_t Status code indicating success or failure.
 */
int8_t stack_init(stack_t * p_stack);

/**
 * @brief Pushes a new element onto the stack.
 * @param p_stack Pointer to the stack to which data will be pushed.
 * @param p_data Pointer to the pre-allocated data to be added to the stack.
 * @return int8_t Status code indicating success or failure.
 */
int8_t stack_push(stack_t * p_stack, void * p_data);

/**
 * @brief Pops the top element from the stack.
 * @param p_stack Pointer to the stack from which data will be popped.
 * @param p_data Pointer to the pre-allocated data to store the removed element.
 * @return int8_t Status code indicating success or failure.
 */
int8_t stack_pop(stack_t * p_stack, void ** p_data);
/**
 * @brief Initializes a pre-allocated queue structure.
 * @param p_queue Pointer to the queue to be initialized.
 * @return int8_t Status code indicating success or failure.
 */
int8_t queue_init(queue_t * p_queue);

/**
 * @brief Enqueues a new element into the queue.
 * @param p_queue Pointer to the queue to which data will be added.
 * @param p_data Pointer to the pre-allocated data to be added to the queue.
 * @return int8_t Status code indicating success or failure.
 */
int8_t queue_enqueue(queue_t * p_queue, void * p_data);

/**
 * @brief Dequeues an element from the queue, deletes node, retains data.
 * @param p_queue Pointer to the queue from which data will be removed.
 * @param p_data Pointer to the pre-allocated data to store the removed element.
 * @return int8_t Status code indicating success or failure.
 */
int8_t queue_dequeue(queue_t * p_queue, void ** p_data);

/**
 * @brief Peeks at the front element of the queue without removing it.
 * @param p_queue Pointer to the queue to be peeked.
 * @return void* Pointer to the front element's data.
 */
void * queue_peek(queue_t * p_queue);

/**
 * @brief Destroys the queue and frees associated data.
 * @param pp_queue Pointer to the pointer of the queue to be destroyed.
 * @return void
 */ 
void queue_destroy(queue_t ** pp_queue);

/**
 * @brief Initializes a hashtable with the specified hash and compare functions.
 * @param pp_hashtable Pointer to the pointer of the hashtable to be initialized.
 * @param hash_func Function pointer to the hash function.
 * @param compare_func Function pointer to the compare function.
 * @return int8_t Status code indicating success or failure.
 */
int8_t hashtable_init(hashtable_t ** pp_hashtable,
    hash_function_t hash_func, compare_function_t compare_func);

/**
 * @brief Inserts a key-value pair into the hashtable. Takes ownership of
 *        p_key and p_value; both are freed on delete/destroy. On an existing
 *        key, the previously stored key and value are freed.
 * @param p_hashtable Pointer to the hashtable.
 * @param p_key Pointer to the key.
 * @param p_value Pointer to the value.
 * @return int8_t Status code indicating success or failure.
 */
int8_t hashtable_insert(hashtable_t * p_hashtable, void * p_key, void * p_value);

/**
 * @brief Searches for a key in the hashtable.
 * @param p_hashtable Pointer to the hashtable.
 * @param p_key Pointer to the key to search for.
 * @param pp_value Double pointer to the location where the found value will be stored.
 * @return int8_t Status code indicating success or failure.
 */
int8_t hashtable_search(hashtable_t * p_hashtable, void * p_key, void ** pp_value);

/**
 * @brief Deletes a key-value pair from the hashtable. Frees the stored key
 *        and value.
 * @param p_hashtable Pointer to the hashtable.
 * @param p_key Pointer to the key to be deleted.
 * @return int8_t Status code indicating success or failure.
 */
int8_t hashtable_delete(hashtable_t * p_hashtable, void * p_key);

/**
 * @brief Destroys the hashtable, freeing all stored keys, values, buckets,
 *        and the structure itself.
 * @param pp_hashtable Pointer to the pointer of the hashtable to be destroyed.
 * @return int8_t Status code indicating success or failure.
 */
int8_t hashtable_destroy(hashtable_t ** pp_hashtable);

/**
 * @brief FNV-1a hash function for null-terminated string keys.
 * @param key Pointer to the null-terminated key string.
 * @return uint64_t Hash value.
 */
uint64_t hash_fnv1a(const void *key);

#endif