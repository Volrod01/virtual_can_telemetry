/* logger.h
 * Simple thread-safe logger for virtual_can_telemetry
 */
#ifndef ECU_UTILS_LOGGER_H
#define ECU_UTILS_LOGGER_H

#include <stdarg.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C"
{
#endif

    typedef enum
    {
        LOG_LEVEL_DEBUG = 0,
        LOG_LEVEL_INFO,
        LOG_LEVEL_WARN,
        LOG_LEVEL_ERROR,
        LOG_LEVEL_FATAL,
        LOG_LEVEL_OFF
    } logger_level_t;

    int logger_parse_args(int argc, char *argv[],
                          logger_level_t *out_requested_level);

    /* Initialize logger.
     * If `filename` is NULL or "-", logging goes to stderr.
     * `level` sets the minimum level to output.
     * Returns 0 on success, -1 on error.
     */
    int logger_init(const char *filename, logger_level_t level);

    /* Close logger and release resources. */
    void logger_close(void);

    /* Change runtime level */
    void logger_set_level(logger_level_t level);
    logger_level_t logger_get_level(void);

    /* Core logging function (used by macros) */
    void logger_log(logger_level_t level, const char *src_file, int src_line,
                    const char *fmt, ...);

    void print_usage(const char *progname);

    int parse_log_level(const char *value, logger_level_t *out_level);
/* Convenience macros */
#define LOG_DEBUG(fmt, ...)                                                    \
    logger_log(LOG_LEVEL_DEBUG, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define LOG_INFO(fmt, ...)                                                     \
    logger_log(LOG_LEVEL_INFO, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define LOG_WARN(fmt, ...)                                                     \
    logger_log(LOG_LEVEL_WARN, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define LOG_ERROR(fmt, ...)                                                    \
    logger_log(LOG_LEVEL_ERROR, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#define LOG_FATAL(fmt, ...)                                                    \
    logger_log(LOG_LEVEL_FATAL, __FILE__, __LINE__, fmt, ##__VA_ARGS__)

#ifdef __cplusplus
}
#endif

#endif /* ECU_UTILS_LOGGER_H */
