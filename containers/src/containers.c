#include "../include/containers.h"
#include <stdlib.h>

/* Allocate a zeroed node and initialize its next pointer and data. */
static node_t * node_create(void * p_data)
{
    node_t * p_node = (node_t *)calloc(1, sizeof(node_t));

    if (NULL != p_node)
    {
        p_node->p_next = NULL;
        p_node->p_data = p_data;
    }

    return p_node;
}

/* Allocate a larger bucket array, rehash every entry into it, then swap it in. */
static container_status_t hashtable_resize(hashtable_t * p_hashtable, uint32_t new_capacity)
{
    if (NULL == p_hashtable)
    {
        return CONTAINER_STATUS_ERROR_INVALID_ARGUMENT;
    }

    hashtable_entry_t ** new_buckets = calloc(new_capacity,
        sizeof(hashtable_entry_t *));

    if (NULL == new_buckets)
    {
        return CONTAINER_STATUS_ERROR_ALLOCATION;
    }

    for (uint32_t i = 0; i < p_hashtable->capacity; i++)
    {
        hashtable_entry_t * p_entry = p_hashtable->pp_buckets[i];

        while (NULL != p_entry)
        {
            hashtable_entry_t * p_next = p_entry->p_next;
            uint64_t hash = p_hashtable->hash_function(p_entry->p_key);
            uint32_t index = hash % new_capacity;
            p_entry->p_next = new_buckets[index];
            new_buckets[index] = p_entry;
            p_entry = p_next;
        }
    }

    free(p_hashtable->pp_buckets);

    p_hashtable->pp_buckets = new_buckets;
    p_hashtable->capacity = new_capacity;

    return CONTAINER_STATUS_OK;
}

/* Reset the list to empty by clearing head, tail, and size. */
container_status_t list_init(list_t * p_list)
{
    if (NULL == p_list)
    {
        return CONTAINER_STATUS_ERROR_INVALID_ARGUMENT;
    }

    p_list->p_head = NULL;
    p_list->p_tail = NULL;
    p_list->size = 0;

    return CONTAINER_STATUS_OK;
}

/* Allocate a node, link it after the tail, then advance the tail. */
container_status_t list_push_back(list_t * p_list, void * p_data)
{
    node_t * p_node = NULL;

    if (NULL == p_list || NULL == p_data)
    {
        return CONTAINER_STATUS_ERROR_INVALID_ARGUMENT;
    }

    p_node = node_create(p_data);
    if (NULL == p_node)
    {
        return CONTAINER_STATUS_ERROR_ALLOCATION;
    }

    if (NULL == p_list->p_tail)
    {
        p_list->p_head = p_node;
    }
    else
    {
        p_list->p_tail->p_next = p_node;
    }

    p_list->p_tail = p_node;
    p_list->size++;

    return CONTAINER_STATUS_OK;
}

/* Allocate a node, link it before the head, then update head and tail. */
container_status_t list_push_front(list_t * p_list, void * p_data)
{
    node_t * p_node = NULL;

    if (NULL == p_list || NULL == p_data)
    {
        return CONTAINER_STATUS_ERROR_INVALID_ARGUMENT;
    }

    p_node = node_create(p_data);
    if (NULL == p_node)
    {
        return CONTAINER_STATUS_ERROR_ALLOCATION;
    }

    p_node->p_next = p_list->p_head;
    p_list->p_head = p_node;

    if (NULL == p_list->p_tail)
    {
        p_list->p_tail = p_node;
    }

    p_list->size++;

    return CONTAINER_STATUS_OK;
}

/* Detach and free the head node, returning its data to the caller. */
container_status_t list_pop_front(list_t * p_list, void ** p_data)
{
    node_t * p_node = NULL;

    if (NULL == p_list || NULL == p_data)
    {
        return CONTAINER_STATUS_ERROR_INVALID_ARGUMENT;
    }

    if (NULL == p_list->p_head)
    {
        return CONTAINER_STATUS_ERROR_EMPTY;
    }

    p_node = p_list->p_head;
    p_list->p_head = p_node->p_next;

    if (NULL == p_list->p_head)
    {
        p_list->p_tail = NULL;
    }

    *p_data = p_node->p_data;
    free(p_node);
    p_list->size--;

    return CONTAINER_STATUS_OK;
}

/* Walk to the last node, unlink it, and return its data. */
container_status_t list_pop_back(list_t * p_list, void ** p_data)
{
    node_t * p_current;
    node_t * p_previous;

    if (NULL == p_list || NULL == p_data)
    {
        return CONTAINER_STATUS_ERROR_INVALID_ARGUMENT;
    }

    if (NULL == p_list->p_tail)
    {
        return CONTAINER_STATUS_ERROR_EMPTY;
    }

    p_current = p_list->p_head;
    p_previous = NULL;

    while (NULL != p_current->p_next)
    {
        p_previous = p_current;
        p_current = p_current->p_next;
    }

    if (NULL == p_previous)
    {
        p_list->p_head = NULL;
        p_list->p_tail = NULL;
    }
    else
    {
        p_previous->p_next = NULL;
        p_list->p_tail = p_previous;
    }

    *p_data = p_current->p_data;
    free(p_current);
    p_list->size--;

    return CONTAINER_STATUS_OK;
}

/* Walk the list head to tail, invoking the callback for each node. */
container_status_t list_traverse(list_t * p_list, void (*callback)(void * p_data))
{
    node_t * p_current;

    if (NULL == p_list || NULL == callback)
    {
        return CONTAINER_STATUS_ERROR_INVALID_ARGUMENT;
    }

    p_current = p_list->p_head;
    while (NULL != p_current)
    {
        callback(p_current->p_data);
        p_current = p_current->p_next;
    }

    return CONTAINER_STATUS_OK;
}

/* Drain every node (freeing its data), then free the list itself. */
void list_destroy(list_t ** pp_list)
{
    if (NULL == pp_list || NULL == *pp_list)
    {
        return;
    }

    list_t * p_list = *pp_list;
    void * p_data = NULL;

    while (CONTAINER_STATUS_OK == list_pop_front(p_list, &p_data))
    {
        free(p_data);
    }

    free(p_list);
    *pp_list = NULL;
}

/* Reset the stack to empty by clearing top and size. */
container_status_t stack_init(stack_t * p_stack)
{
    if (NULL == p_stack)
    {
        return CONTAINER_STATUS_ERROR_INVALID_ARGUMENT;
    }

    p_stack->p_top = NULL;
    p_stack->size = 0;

    return CONTAINER_STATUS_OK;
}

/* Allocate a node and push it onto the top of the stack. */
container_status_t stack_push(stack_t * p_stack, void * p_data)
{
    node_t * p_node = NULL;

    if (NULL == p_stack || NULL == p_data)
    {
        return CONTAINER_STATUS_ERROR_INVALID_ARGUMENT;
    }

    p_node = node_create(p_data);

    if (NULL == p_node)
    {
        return CONTAINER_STATUS_ERROR_ALLOCATION;
    }

    p_node->p_next = p_stack->p_top;
    p_stack->p_top = p_node;
    p_stack->size++;

    return CONTAINER_STATUS_OK;
}

/* Detach and free the top node, returning its data to the caller. */
container_status_t stack_pop(stack_t * p_stack, void ** p_data)
{
    node_t * p_node = NULL;

    if (NULL == p_stack || NULL == p_data)
    {
        return CONTAINER_STATUS_ERROR_INVALID_ARGUMENT;
    }

    if (NULL == p_stack->p_top)
    {
        return CONTAINER_STATUS_ERROR_EMPTY;
    }

    p_node = p_stack->p_top;
    p_stack->p_top = p_node->p_next;
    *p_data = p_node->p_data;
    free(p_node);
    p_stack->size--;

    return CONTAINER_STATUS_OK;
}

/* Drain every node (freeing its data), then free the stack itself. */
void stack_destroy(stack_t ** pp_stack)
{
    if (NULL == pp_stack || NULL == *pp_stack)
    {
        return;
    }

    stack_t * p_stack = *pp_stack;
    void * p_data = NULL;

    while (CONTAINER_STATUS_OK == stack_pop(p_stack, &p_data))
    {
        free(p_data);
    }

    free(p_stack);
    *pp_stack = NULL;
}

/* Reset the queue to empty by clearing head, tail, and size. */
container_status_t queue_init(queue_t * p_queue)
{
    if (NULL == p_queue)
    {
        return CONTAINER_STATUS_ERROR_INVALID_ARGUMENT;
    }

    p_queue->p_head = NULL;
    p_queue->p_tail = NULL;
    p_queue->size = 0;

    return CONTAINER_STATUS_OK;
}

/* Allocate a node, link it after the tail, then advance the tail. */
container_status_t queue_enqueue(queue_t * p_queue, void * p_data)
{
    node_t * p_node = NULL;

    if (NULL == p_queue || NULL == p_data)
    {
        return CONTAINER_STATUS_ERROR_INVALID_ARGUMENT;
    }

    p_node = node_create(p_data);

    if (NULL == p_node)
    {
        return CONTAINER_STATUS_ERROR_ALLOCATION;
    }

    if (NULL == p_queue->p_tail)
    {
        p_queue->p_head = p_node;
    }
    else
    {
        p_queue->p_tail->p_next = p_node;
    }

    p_queue->p_tail = p_node;
    p_queue->size++;

    return CONTAINER_STATUS_OK;
}

/* Detach and free the head node, returning its data to the caller. */
container_status_t queue_dequeue(queue_t * p_queue, void ** p_data)
{
    node_t * p_node;

    if (NULL == p_queue || NULL == p_data)
    {
        return CONTAINER_STATUS_ERROR_INVALID_ARGUMENT;
    }

    if (NULL == p_queue->p_head)
    {
        return CONTAINER_STATUS_ERROR_EMPTY;
    }

    p_node = p_queue->p_head;
    p_queue->p_head = p_node->p_next;

    if (NULL == p_queue->p_head)
    {
        p_queue->p_tail = NULL;
    }

    *p_data = p_node->p_data;
    free(p_node);
    p_queue->size--;

    return CONTAINER_STATUS_OK;
}

/* Return the head node's data without removing it. */
void * queue_peek(queue_t * p_queue)
{
    if (NULL == p_queue || NULL == p_queue->p_head)
    {
        return NULL;
    }

    return p_queue->p_head->p_data;
}

/* Drain every node (freeing its data), then free the queue itself. */
void queue_destroy(queue_t ** pp_queue)
{
    if (NULL == pp_queue || NULL == *pp_queue)
    {
        return;
    }

    queue_t * p_queue = *pp_queue;
    void * p_data = NULL;

    while (CONTAINER_STATUS_OK == queue_dequeue(p_queue, &p_data))
    {
        free(p_data);
    }

    free(p_queue);
    *pp_queue = NULL;
}

/* Seed the FNV offset, then XOR and multiply each byte into the hash. */
uint64_t hash_fnv1a(const void *key)
{
    const uint8_t *bytes = (const uint8_t *)key;
    uint64_t hash = FNV_OFFSET;

    while (*bytes != 0) {
        hash ^= *bytes++;
        hash *= FNV_PRIME;
    }

    return hash;
}

/* Allocate the table and bucket array, then store the hash/compare callbacks. */
container_status_t hashtable_init(hashtable_t ** pp_hashtable,
    hash_function_t hash_func, compare_function_t compare_func)
{
    if ((NULL == pp_hashtable) || (NULL == hash_func) || (NULL == compare_func))
    {
        return CONTAINER_STATUS_ERROR_INVALID_ARGUMENT;
    }

    *pp_hashtable = NULL;

    *pp_hashtable = (hashtable_t *)calloc(1, sizeof(hashtable_t));

    if (NULL == *pp_hashtable)
    {
        return CONTAINER_STATUS_ERROR_ALLOCATION;
    }

    (*pp_hashtable)->pp_buckets = (hashtable_entry_t **)calloc(INITIAL_HASHTABLE_CAPACITY, sizeof(hashtable_entry_t *));

    if (NULL == (*pp_hashtable)->pp_buckets)
    {
        free(*pp_hashtable);
        *pp_hashtable = NULL;
        return CONTAINER_STATUS_ERROR_ALLOCATION;
    }

    (*pp_hashtable)->capacity = INITIAL_HASHTABLE_CAPACITY;
    (*pp_hashtable)->size = 0;
    (*pp_hashtable)->hash_function = hash_func;
    (*pp_hashtable)->compare_function = compare_func;

    return CONTAINER_STATUS_OK;
}

/* Grow if full, then update an existing entry or prepend a new one. */
container_status_t hashtable_insert(hashtable_t * p_hashtable, void * p_key, void * p_value)
{
    if (NULL == p_hashtable || NULL == p_key || NULL == p_value)
    {
        return CONTAINER_STATUS_ERROR_INVALID_ARGUMENT;
    }

    if ((float)p_hashtable->size / p_hashtable->capacity > 1.00f)
    {
        uint32_t new_capacity = p_hashtable->capacity * 2;

        if (new_capacity < p_hashtable->capacity)
        {
            return CONTAINER_STATUS_ERROR_OVERFLOW;
        }

        container_status_t resize_status = hashtable_resize(p_hashtable, new_capacity);

        if (CONTAINER_STATUS_OK != resize_status)
        {
            return resize_status;
        }
    }

    uint32_t index = p_hashtable->hash_function(p_key) % p_hashtable->capacity;
    hashtable_entry_t * p_entry = p_hashtable->pp_buckets[index];

    while (p_entry != NULL)
    {
        if (p_hashtable->compare_function(p_entry->p_key, p_key) == 0)
        {
            free(p_entry->p_value);
            free(p_entry->p_key);
            p_entry->p_key = p_key;
            p_entry->p_value = p_value;
            return CONTAINER_STATUS_OK;
        }
        p_entry = p_entry->p_next;
    }

    p_entry = (hashtable_entry_t *)calloc(1, sizeof(hashtable_entry_t));
    if (NULL == p_entry)
    {
        return CONTAINER_STATUS_ERROR_ALLOCATION;
    }

    p_entry->p_key = p_key;
    p_entry->p_value = p_value;
    p_entry->p_next = p_hashtable->pp_buckets[index];
    p_hashtable->pp_buckets[index] = p_entry;
    p_hashtable->size++;

    return CONTAINER_STATUS_OK;
}

/* Hash to a bucket, scan the chain for the key, and return its value. */
container_status_t hashtable_search(hashtable_t * p_hashtable, void * p_key, void ** pp_value)
{
    if (NULL == p_hashtable || NULL == p_key || NULL == pp_value)
    {
        return CONTAINER_STATUS_ERROR_INVALID_ARGUMENT;
    }

    uint32_t index = p_hashtable->hash_function(p_key) % p_hashtable->capacity;
    hashtable_entry_t * p_entry = p_hashtable->pp_buckets[index];

    while (p_entry != NULL)
    {
        if (p_hashtable->compare_function(p_entry->p_key, p_key) == 0)
        {
            *pp_value = p_entry->p_value;
            return CONTAINER_STATUS_OK;
        }
        p_entry = p_entry->p_next;
    }

    return CONTAINER_STATUS_ERROR_NOT_FOUND;
}

/* Hash to a bucket, unlink the matching entry, and free it plus its key/value. */
container_status_t hashtable_delete(hashtable_t * p_hashtable, void * p_key)
{
    if (NULL == p_hashtable || NULL == p_key)
    {
        return CONTAINER_STATUS_ERROR_INVALID_ARGUMENT;
    }

    uint32_t index = p_hashtable->hash_function(p_key) % p_hashtable->capacity;
    hashtable_entry_t * p_entry = p_hashtable->pp_buckets[index];
    hashtable_entry_t * p_prev = NULL;

    while (p_entry != NULL)
    {
        if (p_hashtable->compare_function(p_entry->p_key, p_key) == 0)
        {
            if (p_prev == NULL)
            {
                p_hashtable->pp_buckets[index] = p_entry->p_next;
            }
            else
            {
                p_prev->p_next = p_entry->p_next;
            }
            free(p_entry->p_key);
            free(p_entry->p_value);
            free(p_entry);
            p_hashtable->size--;
            return CONTAINER_STATUS_OK;
        }
        p_prev = p_entry;
        p_entry = p_entry->p_next;
    }

    return CONTAINER_STATUS_ERROR_NOT_FOUND;
}

/* Free every entry, the bucket array, and the table itself. */
container_status_t hashtable_destroy(hashtable_t ** pp_hashtable)
{
    if (NULL == pp_hashtable || NULL == *pp_hashtable)
    {
        return CONTAINER_STATUS_ERROR_INVALID_ARGUMENT;
    }

    hashtable_t * p_hashtable = *pp_hashtable;

    for (uint32_t i = 0; i < p_hashtable->capacity; i++)
    {
        hashtable_entry_t * p_entry = p_hashtable->pp_buckets[i];
        while (p_entry != NULL)
        {
            hashtable_entry_t * p_next = p_entry->p_next;
            free(p_entry->p_key);
            free(p_entry->p_value);
            free(p_entry);
            p_entry = p_next;
        }
    }

    free(p_hashtable->pp_buckets);
    free(p_hashtable);
    *pp_hashtable = NULL;

    return CONTAINER_STATUS_OK;
}
