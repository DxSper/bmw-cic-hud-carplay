/* The logs' size in the car (src/common/log_cap.h, file_writer.c) on a real file system, and the CarPlay session over many ignition cycles
 * (src/plugin/cpl_clamp.h). usage: test_logs <empty folder> <free MB of its disk>. POSIX: Linux, and the CIC's QNX 6.3.2. The folder's disk should
 * be small (about 40 MB): the last test fills it. */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/uio.h>
#include <time.h>
#include <unistd.h>
#include "file_writer.h"
#ifndef OLD_WRITER
#define CPL_LOG_CAP_FD
#include "log_cap.h"
#else                                                   /* the writer before: no limit */
#define CPL_LOG_MAX (2L * 1024 * 1024)
#define CPL_LOG_KEEP_FREE 0L
#define cp_fw_limit(w, p) ((void)0)
static void cpl_log_aside(const char *p) { (void)p; }
#endif
#include "cpl_clamp.h"

static int g_bad;
static void check(const char *what, int ok) { printf("%s %s\n", ok ? "ok     " : "FAILED ", what); fflush(stdout); g_bad += !ok; }
static char g_dir[100];
static const char *at(const char *n) { static char b[4][160]; static int i; i = (i + 1) & 3; sprintf(b[i], "%s/%s", g_dir, n); return b[i]; }
static long size_of(const char *p) { struct stat s; return stat(p, &s) ? -1 : (long)s.st_size; }
static void nap(int ms) { struct timespec t; t.tv_sec = ms / 1000; t.tv_nsec = ms % 1000 * 1000000L; nanosleep(&t, 0); }
static struct cp_fw *writer(const char *p)
{
    int fd = open(p, O_WRONLY | O_CREAT | O_APPEND, 0644);
    struct cp_fw *w = fd < 0 ? NULL : cp_fw_open(fd, 256u << 10, 0);
    if (w)
        cp_fw_limit(w, strdup(p));       /* the writer keeps the pointer; at() reuses its own */
    return w;
}
/* mb megabytes of numbered lines of 100 bytes; returns the number of the last line. */
static int fill(struct cp_fw *w, double mb, int from)
{
    char l[101];
    struct iovec v;
    int i, n = (int)(mb * 1048576 / 100);
    v.iov_base = l;
    v.iov_len = 100;
    for (i = 0; i < n; i++) {
        int tries = 0;
        sprintf(l, "%8d %-90.90s\n", from + i, "a line of the log");
        while (cp_fw_put(w, &v, 1) && ++tries < 200)
            nap(5);
        if (tries >= 200)
            break;
    }
    cp_fw_flush(w);
    return from + i - 1;
}
static int last_line(const char *p)
{
    char b[101] = "";
    int fd = open(p, O_RDONLY);
    if (fd < 0)
        return -1;
    lseek(fd, -100, SEEK_END);
    if (read(fd, b, 100) != 100)
        b[0] = 0;
    close(fd);
    return atoi(b);
}
static int first_line(const char *p)
{
    char b[9] = "";
    int fd = open(p, O_RDONLY), n = fd < 0 ? -1 : (int)read(fd, b, 8);
    if (fd >= 0)
        close(fd);
    return n == 8 ? atoi(b) : -1;
}
static int first_line_whole(const char *p)
{
    char b[101] = "";
    int fd = open(p, O_RDONLY), n = fd < 0 ? 0 : (int)read(fd, b, 100);
    if (fd >= 0)
        close(fd);
    return n == 100 && b[99] == '\n' && b[8] == ' ';
}
int main(int argc, char **argv)
{
    long most = CPL_LOG_MAX + (256L << 10) + 16384, sum, top = 0;
    int last, i, f;
    struct cp_fw *w;
    if (argc != 3)
        return 2;
    strcpy(g_dir, argv[1]);
    setvbuf(stdout, NULL, _IONBF, 0);

    if (atoi(argv[2]) * 1048576L < CPL_LOG_KEEP_FREE) {      /* a nearly full disk: nothing at all */
        w = writer(at("n.log"));
        fill(w, 1, 1);
        check("nearly full disk: the log takes nothing", size_of(at("n.log")) == 0);
        check("  and the writer goes on (no error kept)", cp_fw_is_file(w, at("n.log")));
        cp_fw_close(w);
        printf(g_bad ? "FAILED\n" : "ALL OK\n");
        return g_bad != 0;
    }
    w = writer(at("a.log"));
    for (last = 0, i = 0; i < 12; i++) {
        last = fill(w, 1, last + 1);
        sum = size_of(at("a.log")) + (size_of(at("a.log.old")) > 0 ? size_of(at("a.log.old")) : 0);
        if (sum > top)
            top = sum;
    }
    printf("        12 MB written: at most %ld KB on the disk, now %ld + %ld KB\n", top / 1024, size_of(at("a.log")) / 1024, size_of(at("a.log.old")) / 1024);
    check("12 MB of log: never more than two full files", top <= 2 * most);
    printf("        a.log: %ld bytes, lines %d to %d; a.log.old: %ld bytes, lines %d to %d; wanted %d\n", size_of(at("a.log")), first_line(at("a.log")),
           last_line(at("a.log")), size_of(at("a.log.old")), first_line(at("a.log.old")), last_line(at("a.log.old")), last);
    check("the newest line is there", last_line(at("a.log")) == last);
    check("the new file begins with a whole line", first_line_whole(at("a.log")));
    check("no line is missing between the old and the new file", first_line(at("a.log")) == last_line(at("a.log.old")) + 1);
    cp_fw_close(w);

    mkdir(at("b.log.old"), 0755);                            /* the old file cannot be put aside */
    f = open(at("b.log.old/x"), O_CREAT | O_WRONLY, 0644);
    close(f);
    w = writer(at("b.log"));
    for (top = 0, last = 0, i = 0; i < 6; i++) {
        last = fill(w, 1, last + 1);
        if (size_of(at("b.log")) > top)
            top = size_of(at("b.log"));
    }
    check("rename refused: the file is emptied, not grown", top <= most && last_line(at("b.log")) == last);
    cp_fw_close(w);

    w = writer(at("c.log"));                                 /* the install stick takes the file away while it is written */
    fill(w, 0.1, 1);
    unlink(at("c.log"));
    fill(w, 3, 1);
    check("file taken away: past its limit the writer begins a new one", cp_fw_is_file(w, at("c.log")) && size_of(at("c.log")) > 0);
    cp_fw_close(w);

    f = open(at("p.log"), O_CREAT | O_WRONLY | O_APPEND, 0644);   /* the plugin's way: opened for each line */
    ftruncate(f, CPL_LOG_MAX + 1);
    close(f);
    cpl_log_aside(at("p.log"));
    check("a full log from an older version is put aside", size_of(at("p.log")) == -1 && size_of(at("p.log.old")) == CPL_LOG_MAX + 1);
    cpl_log_aside(at("p.log"));
    check("  and stays there the second time", size_of(at("p.log.old")) == CPL_LOG_MAX + 1);

    {                                                        /* the disk fills up, then has room again */
        char *z = calloc(1, 65536);
        int g = open(at("fill"), O_CREAT | O_WRONLY, 0644), e;
        w = writer(at("d.log"));
        fill(w, 0.1, 1);
        while (write(g, z, 65536) == 65536);
        while (write(g, z, 512) == 512);
        fill(w, 0.5, 1);
        e = !cp_fw_is_file(w, at("d.log"));
        printf("        disk full: log at %ld KB, %s\n", size_of(at("d.log")) / 1024, e ? "a write failed" : "no write tried");
        close(g);
        unlink(at("fill"));
        if (!cp_fw_is_file(w, at("d.log"))) {                /* cicplay.c, next Connect */
            cp_fw_close(w);
            w = writer(at("d.log"));
        }
        last = fill(w, 0.1, 500000);
        check("room again: the next session logs again", last_line(at("d.log")) == last);
        cp_fw_close(w);
        free(z);
    }
    {                                                        /* 30 drives: ignition off and on */
        CplClamp c;
        long now = 0;
        int busy = 1, ended = 0, again = 0, kept = 0;
        memset(&c, 0, sizeof(c));
        cpl_clamp_seen(&c, 1, busy, 0, now, 5000);
        for (i = 0; i < 30; i++) {
            int a = cpl_clamp_seen(&c, 0, busy, 0, now += 1000, 5000), n, quick = i % 3 == 2, call = i % 3 == 1;
            for (n = 0; n < (quick ? 3 : 8); n++) {
                a = cpl_clamp_tick(&c, busy, call && n < 2, now += 1000, 5000);
                if (a == CPL_CLAMP_END)
                    busy = 0, ended++;
            }
            a = cpl_clamp_seen(&c, 1, busy, 0, now += 1000, 5000);
            if (a == CPL_CLAMP_RESUME && busy)
                kept++;
            if (a == CPL_CLAMP_AGAIN && !busy)
                busy = 1, again++;
        }
        check("30 ignition cycles (logic only): 20 sessions ended and connected again, 10 kept", ended == 20 && again == 20 && kept == 10);
    }
    printf(g_bad ? "FAILED\n" : "ALL OK\n");
    return g_bad != 0;
}
