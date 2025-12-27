#include <asm-generic/errno-base.h>
#include <assert.h>
#include <stdlib.h>

#include "logger.h"

static void test_parse_log_level_valid(void)
{
    logger_level_t level = LOG_LEVEL_OFF;
    int rc = parse_log_level("debug", &level);
    assert(rc == 0);
    assert(level == LOG_LEVEL_DEBUG);

    rc = parse_log_level("INFO", &level);
    assert(rc == 0);
    assert(level == LOG_LEVEL_INFO);

    rc = parse_log_level("Warn", &level);
    assert(rc == 0);
    assert(level == LOG_LEVEL_WARN);

    rc = parse_log_level("ERROR", &level);
    assert(rc == 0);
    assert(level == LOG_LEVEL_ERROR);

    rc = parse_log_level("fatal", &level);
    assert(rc == 0);
    assert(level == LOG_LEVEL_FATAL);

    rc = parse_log_level("off", &level);
    assert(rc == 0);
    assert(level == LOG_LEVEL_OFF);
}

static void test_parse_log_level_invalid(void)
{
    logger_level_t level = LOG_LEVEL_INFO;
    int rc = parse_log_level("verbose", &level);
    assert(rc != 0);
    assert(level == LOG_LEVEL_INFO);
}

static void test_logger_parse_args_defaults(void)
{
    char *argv[] = { "ecu_engine" };
    logger_level_t requested = LOG_LEVEL_FATAL;
    int rc = logger_parse_args(1, argv, &requested);
    assert(rc == 0);
    assert(requested == LOG_LEVEL_INFO);
}

static void test_logger_parse_args_custom_level(void)
{
    char *argv[] = { "ecu_engine", "--log-level", "warn" };
    logger_level_t requested = LOG_LEVEL_INFO;
    int rc = logger_parse_args(3, argv, &requested);
    assert(rc == 0);
    assert(requested == LOG_LEVEL_WARN);
}

static void test_logger_parse_args_errors(void)
{
    char *argv_missing[] = { "ecu_engine", "--log-level" };
    logger_level_t requested = LOG_LEVEL_INFO;
    int rc = logger_parse_args(2, argv_missing, &requested);
    assert(rc == -EINVAL);

    char *argv_help[] = { "ecu_engine", "--help" };
    requested = LOG_LEVEL_INFO;
    rc = logger_parse_args(2, argv_help, &requested);
    assert(rc == -EINVAL);

    char *argv_unknown[] = { "ecu_engine", "--unknown" };
    requested = LOG_LEVEL_INFO;
    rc = logger_parse_args(2, argv_unknown, &requested);
    assert(rc == -EINVAL);
}

static void test_logger_runtime_level(void)
{
    int rc = logger_init(NULL, LOG_LEVEL_DEBUG);
    assert(rc == 0);
    assert(logger_get_level() == LOG_LEVEL_DEBUG);

    logger_set_level(LOG_LEVEL_ERROR);
    assert(logger_get_level() == LOG_LEVEL_ERROR);

    logger_close();
}

int main(void)
{
    test_parse_log_level_valid();
    test_parse_log_level_invalid();
    test_logger_parse_args_defaults();
    test_logger_parse_args_custom_level();
    test_logger_parse_args_errors();
    test_logger_runtime_level();
    return EXIT_SUCCESS;
}
