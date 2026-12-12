/**
 * @file logger.c
 * @brief Implementation of the lightweight file-based logging library.
 */

#include "logger.h"

#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/**
 * @brief Format used by strftime() to render a message timestamp.
 */
#define LOGGER_TIMESTAMP_FORMAT "%Y-%m-%d %H:%M:%S"

/**
 * @brief Capacity of the timestamp buffer in bytes.
 *
 * The longest possible timestamp produced by LOGGER_TIMESTAMP_FORMAT is
 * "YYYY-MM-DD HH:MM:SS" (19 characters), so 20 bytes are sufficient
 * including the terminating NUL.
 */
#define LOGGER_TIMESTAMP_BUFFER_SIZE 20u

/**
 * @brief Internal representation of a logger instance.
 */
struct logger
{
    FILE * p_file;         /**< Handle to the open log file. */
    log_level_t threshold; /**< Minimum severity that is recorded. */
    pthread_mutex_t lock;  /**< Serializes access to the log file. */
};

/**
 * @brief Maps a log level to its human-readable label.
 *
 * @param level Severity to look up.
 *
 * @return const char * String label for the level, or "UNKNOWN" if @p level
 *         is not a valid ::log_level_t value.
 */
static const char * logger_level_to_string(log_level_t level)
{
    static const char * const pp_level_strings[] =
    {
        "TRACE",
        "DEBUG",
        "INFO",
        "WARNING",
        "ERROR",
        "FATAL"
    };

    if ((level < LOG_LEVEL_TRACE) || (level > LOG_LEVEL_FATAL))
    {
        return "UNKNOWN";
    }

    return pp_level_strings[level];
}

/**
 * @brief Renders the current local time into a caller-provided buffer.
 *
 * @param p_buffer Destination buffer, at least @p buffer_size bytes long.
 * @param buffer_size Capacity of @p p_buffer in bytes.
 */
static void logger_get_timestamp(char * p_buffer, size_t buffer_size)
{
    time_t raw_time = time(NULL);
    struct tm time_info;

    if (((time_t)-1 == raw_time) ||
        (NULL == localtime_r(&raw_time, &time_info)))
    {
        (void)strncpy(p_buffer, "UNKNOWN", buffer_size);
        return;
    }

    (void)strftime(p_buffer, buffer_size, LOGGER_TIMESTAMP_FORMAT, &time_info);
}

int8_t logger_init(logger_t ** pp_logger, const char * p_file_path)
{
    logger_t * p_logger = NULL;

    if ((NULL == pp_logger) || (NULL != *pp_logger) || (NULL == p_file_path))
    {
        return -1;
    }

    p_logger = (logger_t *)calloc(1, sizeof(logger_t));

    if (NULL == p_logger)
    {
        return -1;
    }

    p_logger->p_file = fopen(p_file_path, "a");

    if (NULL == p_logger->p_file)
    {
        free(p_logger);
        return -1;
    }

    p_logger->threshold = LOG_LEVEL_INFO;

    if (0 != pthread_mutex_init(&p_logger->lock, NULL))
    {
        (void)fclose(p_logger->p_file);
        free(p_logger);
        return -1;
    }

    *pp_logger = p_logger;

    return 0;
}

int8_t logger_set_level(logger_t * p_logger, log_level_t level)
{
    if ((NULL == p_logger) ||
        (level < LOG_LEVEL_TRACE) || (level > LOG_LEVEL_FATAL))
    {
        return -1;
    }

    p_logger->threshold = level;

    return 0;
}

int8_t logger_log(logger_t * p_logger, log_level_t level,
                  const char * p_format, ...)
{
    char timestamp[LOGGER_TIMESTAMP_BUFFER_SIZE];
    va_list args;

    if ((NULL == p_logger) || (NULL == p_format) ||
        (level < LOG_LEVEL_TRACE) || (level > LOG_LEVEL_FATAL))
    {
        return -1;
    }

    if (level < p_logger->threshold)
    {
        return 0;
    }

    if (0 != pthread_mutex_lock(&p_logger->lock))
    {
        return -1;
    }

    logger_get_timestamp(timestamp, sizeof(timestamp));

    (void)fprintf(p_logger->p_file, "[%s] [%s] ", timestamp,
                  logger_level_to_string(level));

    va_start(args, p_format);
    (void)vfprintf(p_logger->p_file, p_format, args);
    va_end(args);

    (void)fputc('\n', p_logger->p_file);
    (void)fflush(p_logger->p_file);

    (void)pthread_mutex_unlock(&p_logger->lock);

    return 0;
}

int8_t logger_destroy(logger_t ** pp_logger)
{
    logger_t * p_logger = NULL;

    if ((NULL == pp_logger) || (NULL == *pp_logger))
    {
        return -1;
    }

    p_logger = *pp_logger;

    (void)fflush(p_logger->p_file);
    (void)fclose(p_logger->p_file);
    (void)pthread_mutex_destroy(&p_logger->lock);
    free(p_logger);
    *pp_logger = NULL;

    return 0;
}
