/* Simple logger implementation
 */

#include "../include/logger.h"

#include <errno.h>
#include <pthread.h>
#include <string.h>
#include <sys/time.h>
#include <sys/types.h>
#include <time.h>
#include <unistd.h>

static FILE *log_fp = NULL;
static logger_level_t log_level = LOG_LEVEL_INFO;
static pthread_mutex_t log_lock = PTHREAD_MUTEX_INITIALIZER;

static const char *level_names[] = { "DEBUG", "INFO ", "WARN ",
                                     "ERROR", "FATAL", "OFF  " };

int logger_parse_args(int argc, char *argv[],
                      logger_level_t *out_requested_level)
{
    logger_level_t requested_level = LOG_LEVEL_INFO;

    for (int i = 1; i < argc; ++i)
    {
        if (strcmp(argv[i], "--log-level") == 0)
        {
            if (i + 1 >= argc)
            {
                return -EINVAL;
            }
            logger_level_t parsed_level;
            if (parse_log_level(argv[i + 1], &parsed_level) != 0)
            {
                return -EINVAL;
            }
            requested_level = parsed_level;
            ++i;
        }
        else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0)
        {
            return -EINVAL;
        }
        else
        {
            return -EINVAL;
        }
    }

    *out_requested_level = requested_level;
    return 0;
}

int parse_log_level(const char *value, logger_level_t *out_level)
{
    struct level_entry
    {
        const char *name;
        logger_level_t level;
    };

    static const struct level_entry levels[] = {
        { "debug", LOG_LEVEL_DEBUG }, { "info", LOG_LEVEL_INFO },
        { "warn", LOG_LEVEL_WARN },   { "warning", LOG_LEVEL_WARN },
        { "error", LOG_LEVEL_ERROR }, { "fatal", LOG_LEVEL_FATAL },
        { "off", LOG_LEVEL_OFF }
    };

    for (size_t i = 0; i < sizeof(levels) / sizeof(levels[0]); ++i)
    {
        if (strcasecmp(value, levels[i].name) == 0)
        {
            *out_level = levels[i].level;
            return 0;
        }
    }
    return -1;
}

void print_usage(const char *progname)
{
    fprintf(stderr,
            "Usage: %s [--log-level <debug|info|warn|error|fatal|off>]\n",
            progname);
}

int logger_init(const char *filename, logger_level_t level)
{
    if (filename == NULL || strcmp(filename, "-") == 0)
    {
        log_fp = stderr;
    }
    else
    {
        FILE *f = fopen(filename, "a");
        if (!f)
            return -1;
        log_fp = f;
    }
    log_level = level;
    return 0;
}

void logger_close(void)
{
    if (log_fp && log_fp != stderr)
    {
        fclose(log_fp);
    }
    log_fp = NULL;
}

void logger_set_level(logger_level_t level)
{
    log_level = level;
}

logger_level_t logger_get_level(void)
{
    return log_level;
}

void logger_log(logger_level_t level, const char *src_file, int src_line,
                const char *fmt, ...)
{
    if (level < log_level || log_level == LOG_LEVEL_OFF)
        return;

    FILE *out = log_fp ? log_fp : stderr;

    char timestr[64];
    time_t t = time(NULL);
    struct tm tm;
    localtime_r(&t, &tm);
    strftime(timestr, sizeof(timestr), "%Y-%m-%d %H:%M:%S", &tm);

    struct timeval tv;
    gettimeofday(&tv, NULL);
    long microseconds = tv.tv_usec;

    pid_t pid = getpid();

    pthread_mutex_lock(&log_lock);

    fprintf(out, "%s.%06ld [%s] (pid:%d) %s:%d: ", timestr, microseconds,
            level_names[level], (int)pid, src_file, src_line);

    va_list ap;
    va_start(ap, fmt);
    vfprintf(out, fmt, ap);
    va_end(ap);

    fprintf(out, "\n");
    fflush(out);

    pthread_mutex_unlock(&log_lock);
}
