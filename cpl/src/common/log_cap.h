/* The size of the logs in the car. A log past CPL_LOG_MAX becomes <name>.old, in place of the one before, and a new one is
 * begun, so one log never takes much more than twice CPL_LOG_MAX. Where that cannot be done (rename refused, disk full) the
 * file is emptied instead: it never goes on growing. The idea is m-zeb's (wdijahah/bmw-cic-mmi#28).
 * Plain C; whoever includes this declares the file calls (CPPlugin has no libc headers). */
#ifndef CPL_LOG_CAP_H
#define CPL_LOG_CAP_H

#ifndef CPL_LOG_MAX
#define CPL_LOG_MAX (2L * 1024 * 1024)
#endif
/* The two large logs are not written while the disk has less free than this: the CIC keeps files of its own there. */
#ifndef CPL_LOG_KEEP_FREE
#define CPL_LOG_KEEP_FREE (16L * 1024 * 1024)
#endif

/* path, if it is (still) past CPL_LOG_MAX, is put aside or emptied. Safe from two writers at once: the second finds the
 * new, short file. */
static void cpl_log_aside(const char *path)
{
    char old[128];
    unsigned n = 0, k;
    long size;
    int f = open(path, O_WRONLY, 0);
    if (f < 0)
        return;
    size = lseek(f, 0, 2 /* SEEK_END */);
    close(f);
    if (size <= CPL_LOG_MAX)
        return;
    while (path[n] && n < sizeof(old) - 5) {
        old[n] = path[n];
        n++;
    }
    if (!path[n]) {
        for (k = 0; k < 5; k++)
            old[n + k] = ".old"[k];
        if (rename(path, old) == 0)
            return;
    }
    f = open(path, O_WRONLY | O_TRUNC, 0);
    if (f >= 0)
        close(f);
}

#ifdef CPL_LOG_CAP_FD
#include <string.h>
#include <sys/statvfs.h>
/* 1 if the disk that holds the file open at fd has room for logs; also if it cannot be asked. */
static int cpl_log_room(int fd)
{
    struct statvfs v;
    memset(&v, 0, sizeof(v));
    return fstatvfs(fd, &v) != 0 || !v.f_bsize ||
           (double)v.f_bavail * (double)(v.f_frsize ? v.f_frsize : v.f_bsize) >= (double)CPL_LOG_KEEP_FREE;
}
/* How much of the n bytes at b to write in one go: up to the end of the last whole line, all of it if there is none. */
static size_t cpl_log_cut(const char *b, size_t n)
{
    size_t k = n;
    while (k && b[k - 1] != '\n')
        k--;
    return k ? k : n;
}
/* For a file that stays open, before a write that begins a line: past CPL_LOG_MAX fd goes on as the new file. */
static void cpl_log_turn(int fd, const char *path)
{
    int f;
    if (lseek(fd, 0, 2 /* SEEK_END */) <= CPL_LOG_MAX)
        return;
    cpl_log_aside(path);
    f = open(path, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (f < 0) {
        ftruncate(fd, 0);
        return;
    }
    if (dup2(f, fd) < 0)
        ftruncate(fd, 0);
    close(f);
}
#endif
#endif
