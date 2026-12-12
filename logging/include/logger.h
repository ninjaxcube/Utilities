/**
 * @file logger.h
 * @brief Public interface for the lightweight file-based logging library.
 *
 * The logger module provides a simple, thread-safe logging facility that
 * records messages in a user-specified file. Every recorded entry is
 * prefixed with the current local timestamp and a priority-level label so
 * that errors, warnings, and informational events can be reviewed in
 * chronological order.
 *
 * Messages are filtered by a configurable severity threshold. Only messages
 * whose level is greater than or equal to the threshold are written to the
 * log file; all lower-priority messages are silently discarded.
 *
 * @note This module targets POSIX (UNIX) environments and must be linked
 *       against the pthread library for thread safety.
 *
 * @par Usage example
 * @code
 * logger_t * p_logger = NULL;
 *
 * if (0 != logger_init(&p_logger, "application.log"))
 * {
 *     // Handle initialization failure.
 * }
 *
 * (void)logger_set_level(p_logger, LOG_LEVEL_DEBUG);
 *
 * LOGGER_INFO(p_logger, "Application started");
 * LOGGER_WARNING(p_logger, "Disk usage at %d percent", 85);
 * LOGGER_ERROR(p_logger, "Failed to open %s", "/tmp/missing.conf");
 *
 * (void)logger_destroy(&p_logger);
 * @endcode
 */

#ifndef LOGGER_H
#define LOGGER_H

#include <stdint.h>

/**
 * @brief Log message priority levels, ordered from least to most severe.
 *
 * The numeric values are used both as the runtime filtering threshold and as
 * an index into the internal level-label lookup table, so their ordering
 * must not be changed.
 */
typedef enum log_level
{
    LOG_LEVEL_TRACE = 0, /**< Fine-grained diagnostic tracing information. */
    LOG_LEVEL_DEBUG,     /**< Debugging information. */
    LOG_LEVEL_INFO,      /**< Informational messages. */
    LOG_LEVEL_WARNING,   /**< Warning conditions. */
    LOG_LEVEL_ERROR,     /**< Error conditions. */
    LOG_LEVEL_FATAL      /**< Fatal conditions. */
} log_level_t;

/**
 * @brief Opaque handle to a logger instance.
 *
 * The internal layout of this type is private to the implementation. All
 * logger state is manipulated exclusively through the functions declared in
 * this header.
 */
typedef struct logger logger_t;

/**
 * @brief Creates a logger and opens (or creates) the associated log file.
 *
 * The log file is opened in append mode so that repeated runs of the
 * application accumulate in the same file.
 *
 * @param pp_logger Pointer to a logger pointer that receives the newly
 *                  allocated handle. The pointed-to pointer must be NULL on
 *                  entry.
 * @param p_file_path Null-terminated path of the log file to open or create.
 *
 * @return int8_t 0 on success, or -1 if an argument is invalid or a system
 *         resource (memory, file, or mutex) could not be acquired.
 */
int8_t logger_init(logger_t ** pp_logger, const char * p_file_path);

/**
 * @brief Sets the minimum severity that will be recorded by the logger.
 *
 * Messages whose level is below the configured threshold are silently
 * discarded.
 *
 * @param p_logger Pointer to the logger to configure.
 * @param level Minimum level to record. Must be a valid ::log_level_t value.
 *
 * @return int8_t 0 on success, or -1 if an argument is invalid.
 */
int8_t logger_set_level(logger_t * p_logger, log_level_t level);

/**
 * @brief Writes a formatted message to the log file.
 *
 * The message is written only if @p level is greater than or equal to the
 * logger's configured threshold. Each recorded entry is prefixed with the
 * current timestamp and the level label, followed by the user-provided
 * message and a newline. The output is flushed after each entry so that
 * messages are visible immediately.
 *
 * @param p_logger Pointer to the logger to write to.
 * @param level Severity of the message. Must be a valid ::log_level_t value.
 * @param p_format printf-style format string describing the message.
 * @param ... Optional arguments matched to the format specifiers in
 *            @p p_format.
 *
 * @return int8_t 0 on success (including when the message was filtered out),
 *         or -1 if an argument is invalid or locking the logger failed.
 */
int8_t logger_log(logger_t * p_logger, log_level_t level,
                  const char * p_format, ...);

/**
 * @brief Flushes, closes, and releases all resources held by the logger.
 *
 * After this call the handle is set to NULL and must not be used again.
 *
 * @param pp_logger Pointer to the logger pointer to destroy.
 *
 * @return int8_t 0 on success, or -1 if an argument is invalid.
 */
int8_t logger_destroy(logger_t ** pp_logger);

/**
 * @brief Convenience macro that records a trace-level message.
 */
#define LOGGER_TRACE(p_logger, ...) \
    logger_log((p_logger), LOG_LEVEL_TRACE, __VA_ARGS__)

/**
 * @brief Convenience macro that records a debug-level message.
 */
#define LOGGER_DEBUG(p_logger, ...) \
    logger_log((p_logger), LOG_LEVEL_DEBUG, __VA_ARGS__)

/**
 * @brief Convenience macro that records an info-level message.
 */
#define LOGGER_INFO(p_logger, ...) \
    logger_log((p_logger), LOG_LEVEL_INFO, __VA_ARGS__)

/**
 * @brief Convenience macro that records a warning-level message.
 */
#define LOGGER_WARNING(p_logger, ...) \
    logger_log((p_logger), LOG_LEVEL_WARNING, __VA_ARGS__)

/**
 * @brief Convenience macro that records an error-level message.
 */
#define LOGGER_ERROR(p_logger, ...) \
    logger_log((p_logger), LOG_LEVEL_ERROR, __VA_ARGS__)

/**
 * @brief Convenience macro that records a fatal-level message.
 */
#define LOGGER_FATAL(p_logger, ...) \
    logger_log((p_logger), LOG_LEVEL_FATAL, __VA_ARGS__)

#endif /* LOGGER_H */
