/**
 * @file    log.h
 * @brief   Header-only raw logging utilities.
 *
 * Provides low-level output helpers:
 * - leveled logs (`LOG_INFO`, `LOG_ERROR`, ...)
 * - raw stream writes (`log_rawf`, `log_rawlnf`, `log_rawlnf_flush`)
 *
 * Module-specific wrappers should be defined in the corresponding module
 * headers, not in this file.
 *
 * @author  J.W Moolman
 * @date    2026-04-07
 */

#ifndef LOG_H_
#define LOG_H_

#include <stdio.h>
#include <stdarg.h>
#include <time.h>

#ifndef LOG_STREAM
#  define LOG_STREAM stderr
#endif

#ifndef LOG_MODULE
#  define LOG_MODULE ""               /* optional prefix, e.g. "MYAPP" */
#endif

#ifndef LOG_COLOR
#  define LOG_COLOR 0
#endif

/* Log levels (higher number = less important) */
#define LOG_LEVEL_NONE   0
#define LOG_LEVEL_FATAL  1
#define LOG_LEVEL_ERROR  2
#define LOG_LEVEL_WARN   3
#define LOG_LEVEL_INFO   4
#define LOG_LEVEL_DEBUG  5

#ifndef LOG_LEVEL
#  define LOG_LEVEL LOG_LEVEL_INFO
#endif

/* Thread safety - flockfile is the standard POSIX way to protect FILE* */
#ifdef LOG_THREAD_SAFE
#  define __LOG_LOCK()    flockfile(LOG_STREAM)
#  define __LOG_UNLOCK()  funlockfile(LOG_STREAM)
#else
#  define __LOG_LOCK()    do {} while (0)
#  define __LOG_UNLOCK()  do {} while (0)
#endif

/* Colors */
#if LOG_COLOR
#  define __LOG_RESET   "\x1b[0m"
#  define __LOG_FATAL   "\x1b[1;31m"   /* bold red   */
#  define __LOG_ERROR   "\x1b[31m"     /* red        */
#  define __LOG_WARN    "\x1b[1;33m"   /* bold yellow*/
#  define __LOG_INFO    "\x1b[32m"     /* green      */
#  define __LOG_DEBUG   "\x1b[36m"     /* cyan       */
#else
#  define __LOG_RESET   ""
#  define __LOG_FATAL   ""
#  define __LOG_ERROR   ""
#  define __LOG_WARN    ""
#  define __LOG_INFO    ""
#  define __LOG_DEBUG   ""
#endif

/* --- raw output utilities ------------------------------------------------- */

static inline void log_rawf(const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  __LOG_LOCK();
  vfprintf(LOG_STREAM, fmt, args);
  __LOG_UNLOCK();
  va_end(args);
}

static inline void log_rawlnf(const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  __LOG_LOCK();
  vfprintf(LOG_STREAM, fmt, args);
  fputc('\n', LOG_STREAM);
  __LOG_UNLOCK();
  va_end(args);
}

static inline void log_rawlnf_flush(const char *fmt, ...) {
  va_list args;
  va_start(args, fmt);
  __LOG_LOCK();
  vfprintf(LOG_STREAM, fmt, args);
  fputc('\n', LOG_STREAM);
  fflush(LOG_STREAM);
  __LOG_UNLOCK();
  va_end(args);
}

static inline void log_flush(void) {
  __LOG_LOCK();
  fflush(LOG_STREAM);
  __LOG_UNLOCK();
}

/* Internal helper */
#define __LOG_PRINT(color, level, fmt, ...) do { \
    time_t now = time(NULL); \
    struct tm tm_info = {0}; \
    char time_buf[20]; \
    localtime_r(&now, &tm_info); \
    strftime(time_buf, sizeof(time_buf), "%Y-%m-%d %H:%M:%S", &tm_info); \
    __LOG_LOCK(); \
    fprintf(LOG_STREAM, "%s[%s] [%s] %s%s%s:%d %s(): " fmt __LOG_RESET "\n", \
            color, time_buf, level, \
            LOG_MODULE[0] ? "[" LOG_MODULE "] " : "", \
            __FILE__, __LINE__, __func__, ##__VA_ARGS__); \
    __LOG_UNLOCK(); \
} while (0)

/* Public macros - completely removed by preprocessor when disabled */
#if LOG_LEVEL >= LOG_LEVEL_FATAL
#  define LOG_FATAL(fmt, ...) __LOG_PRINT(__LOG_FATAL, "FATAL", fmt, ##__VA_ARGS__)
#else
#  define LOG_FATAL(fmt, ...) do {} while (0)
#endif

#if LOG_LEVEL >= LOG_LEVEL_ERROR
#  define LOG_ERROR(fmt, ...) __LOG_PRINT(__LOG_ERROR, "ERROR", fmt, ##__VA_ARGS__)
#else
#  define LOG_ERROR(fmt, ...) do {} while (0)
#endif

#if LOG_LEVEL >= LOG_LEVEL_WARN
#  define LOG_WARN(fmt, ...)  __LOG_PRINT(__LOG_WARN,  "WARN ", fmt, ##__VA_ARGS__)
#else
#  define LOG_WARN(fmt, ...)  do {} while (0)
#endif

#if LOG_LEVEL >= LOG_LEVEL_INFO
#  define LOG_INFO(fmt, ...)  __LOG_PRINT(__LOG_INFO,  "INFO ", fmt, ##__VA_ARGS__)
#else
#  define LOG_INFO(fmt, ...)  do {} while (0)
#endif

#if LOG_LEVEL >= LOG_LEVEL_DEBUG
#  define LOG_DEBUG(fmt, ...) __LOG_PRINT(__LOG_DEBUG, "DEBUG", fmt, ##__VA_ARGS__)
#else
#  define LOG_DEBUG(fmt, ...) do {} while (0)
#endif

#endif /* LOG_H_ */
