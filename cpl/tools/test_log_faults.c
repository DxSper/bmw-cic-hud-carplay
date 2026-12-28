/* The logs when the system refuses: open, dup2 or rename fails, a write takes only a part or nothing (src/common/log_cap.h, file_writer.c).
 * usage: test_log_faults <empty folder with 40 MB free>. POSIX: Linux, and the CIC's QNX 6.3.2. */
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/uio.h>
#include <time.h>
#include <unistd.h>

static volatile int f_open, f_trunc, f_dup2, f_rename, f_writes;       /* how many calls fail from now on */
static volatile int f_slow, f_short, f_room = -1;                /* writes take a third; bytes until the disk is full */
static int t_open(const char *p, int fl, ...)
{
    if ((fl & O_CREAT) && !(fl & O_EXCL) && f_open > 0) { f_open--; errno = EMFILE; return -1; }
    if ((fl & O_TRUNC) && f_trunc > 0) { f_trunc--; errno = EACCES; return -1; }
    return open(p, fl, 0644);
}
static int t_dup2(int a, int b) { if (f_dup2 > 0) { f_dup2--; errno = EBUSY; return -1; } return dup2(a, b); }
static int t_rename(const char *a, const char *b) { if (f_rename > 0) { f_rename--; errno = EACCES; return -1; } if (f_slow) usleep(f_slow); return rename(a, b); }
static ssize_t t_write(int fd, const void *b, size_t n)
{
    ssize_t k;
    f_writes++;
    if (f_short && n > 3) n /= 3;
    if (f_room == 0) { errno = ENOSPC; return -1; }
    if (f_room > 0 && n > (size_t)f_room) n = (size_t)f_room;
    k = write(fd, b, n);
    if (f_room > 0 && k > 0) f_room -= (int)k;
    return k;
}
#define open t_open
#define dup2 t_dup2
#define rename t_rename
#define write t_write
#define CPL_LOG_LINE
#include "file_writer.c"
#ifdef OLD_WRITER                                        /* the code before: no counts, a line in three writes */
#define COUNTS 0
static struct { unsigned long asked, written, lost; } g_log_n;
static void cpl_log_line(const char *p, const char *h, unsigned k, const char *s)
{
    int f = open(p, O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (f < 0) return;
    if (write(f, h, k) < 0) { close(f); return; }
    if (write(f, s, strlen(s)) >= 0) { (void)!write(f, "\n", 1); }
    close(f);
}
#else
#define COUNTS 1
#endif

static int g_bad;
static char g_p[100], g_o[100];
static void check(const char *what, int ok) { printf("%s   %s\n", ok ? "ok     " : "FAILED ", what); fflush(stdout); g_bad += !ok; }
static long size_of(const char *p) { struct stat s; return stat(p, &s) ? -1 : (long)s.st_size; }
static struct cp_fw *writer(void)
{
    struct cp_fw *w;
    unlink(g_p); rmdir(g_o); unlink(g_o);
    w = cp_fw_open(open(g_p, O_WRONLY | O_CREAT | O_APPEND, 0644), 256u << 10, 0);
    cp_fw_limit(w, g_p);
    return w;
}
static int g_line;                                       /* lines of 100 bytes, numbered from 1 in each case */
static void fill(struct cp_fw *w, int kb)
{
    char l[101];
    struct iovec v;
    struct timespec t = { 0, 5000000 };
    int i, n = kb * 1024 / 100, tries = 0;
    v.iov_base = l; v.iov_len = 100;
    for (i = 0; i < n && tries < 200; i++) {
        sprintf(l, "%8d %-90.90s\n", ++g_line, "a line of the log");
        for (tries = 0; cp_fw_put(w, &v, 1) && ++tries < 200; ) nanosleep(&t, 0);
    }
    cp_fw_flush(w);
}
/* Every line of the file whole and in order; the number of the first line, 0 if not (or empty). */
static int whole(const char *p)
{
    char b[101] = "";
    FILE *f = fopen(p, "r");
    int first = 0, last = 0, k;
    if (!f) return 0;
    while ((k = (int)fread(b, 1, 100, f)) == 100) {
        if (b[0] == '(') {                               /* the writer's own notice of what is missing */
            char *e = strchr(b, '\n');
            if (!e || !strstr(b, "bytes of log lost here)")) { first = 0; k = 0; break; }
            fseek(f, (long)(e + 1 - b) - 100, SEEK_CUR);
            continue;
        }
        if (b[99] != '\n' || b[8] != ' ' || atoi(b) <= last) { first = 0; k = 0; break; }
        last = atoi(b);
        if (!first) first = last;
    }
    fclose(f);
    return k ? 0 : first;
}
static void counts(struct cp_fw *w, int all)
{
    struct cp_fw_stats s;
    cp_fw_get_stats(w, &s, 0);
#if COUNTS
    printf("          bytes accepted %lu, written %lu, lost %lu; log %ld, .old %ld\n", s.accepted, s.written, s.lost, size_of(g_p), size_of(g_o));
    check("accepted = written + lost", s.accepted == s.written + s.lost);
    check(all ? "nothing lost, and flush says so" : "the loss is counted, and flush does not report success", all ? !s.lost && cp_fw_flush(w) == 0 : s.lost && cp_fw_flush(w) != 0);
#else
    (void)all;
    printf("          log %ld, .old %ld\n", size_of(g_p), size_of(g_o));
#endif
}
#define MOST (CPL_LOG_MAX + 16384L)
static void turn_case(const char *name, volatile int *fault, int times)
{
    struct cp_fw *w = writer();
    long kept;
    printf("%s\n", name);
    g_line = 0;
    fill(w, 1900);
    *fault = times;
    fill(w, 1000);                                       /* passes the limit once */
    kept = size_of(g_o);
    printf("          after the fault: log %ld, .old %ld\n", size_of(g_p), kept);
    check("the log put aside is kept, from its first line", kept > CPL_LOG_MAX && whole(g_o) == 1);
    check("  and does not grow", kept <= MOST);
    if (times > 1000) {
        fill(w, 5000);
        check("5 MB more while it still fails: .old untouched", size_of(g_o) == kept && whole(g_o) == 1);
        *fault = 0;
        fill(w, 300);
    }
    check("then the new log goes on with whole lines", whole(g_p) > 1);
    counts(w, 0);
    *fault = 0;
    cp_fw_close(w);
}
static void *both(void *u) { int i; (void)u; for (i = 0; i < 20; i++) { cpl_log_line(g_p, "12 ", 3, "from two libraries"); usleep(500); } return NULL; }
int main(int argc, char **argv)
{
    struct cp_fw *w;
    char t[200];
    int i, c, most, n0, extra = 0;
    FILE *f;
    if (argc != 2) return 2;
    sprintf(g_p, "%s/f.log", argv[1]); sprintf(g_o, "%s.old", g_p);
    turn_case("rename works, the new file cannot be opened, once", &f_open, 1);
    turn_case("rename works, the new file cannot be opened, for long", &f_open, 1 << 30);
    turn_case("rename works, dup2 fails, once", &f_dup2, 1);
    turn_case("rename works, dup2 fails, for long", &f_dup2, 1 << 30);

    printf("neither rename nor emptying works\n");
    w = writer(); g_line = 0; f_rename = f_trunc = 1 << 30;
    fill(w, 6000);
    check("the log stops at its limit", size_of(g_p) <= MOST);
    counts(w, 0);
    f_rename = f_trunc = 0; cp_fw_close(w);

    printf("every write takes a third\n");
    w = writer(); g_line = 0; f_short = 1;
    fill(w, 1000);
    check("all lines there, whole", whole(g_p) == 1 && size_of(g_p) == g_line * 100L);
    counts(w, 1);
    f_short = 0; cp_fw_close(w);

    printf("a write takes a part, the next one fails\n");
    w = writer(); g_line = 0; f_room = 50050;
    fill(w, 500);
    check("the size is what was written", size_of(g_p) == 50050);
    check("the writer is not taken for a good one", !cp_fw_is_file(w, g_p));
    counts(w, 0);
    f_room = -1; cp_fw_close(w);

    printf("the lines of HmiMain's log\n");
    unlink(g_p); most = 0;
#define LINE(s) (n0 = f_writes, cpl_log_line(g_p, "12 ", 3, s), most = f_writes - n0 > most ? f_writes - n0 : most)
    LINE("first");
    f_room = 10; LINE("cut after ten bytes"); f_room = 0; LINE("nothing of this one"); LINE("nor of this one"); f_room = -1;
    LINE("after the fault"); LINE("last");
    f_short = 1; LINE("a third at a time, longer than what two writes take"); f_short = 0;
    LINE("end");
    printf("          bytes asked %lu, written %lu, lost %lu; log %ld; at most %d writes a line\n", g_log_n.asked, g_log_n.written, g_log_n.lost, size_of(g_p), most);
    for (i = c = 0, f = fopen(g_p, "r"); f && fgets(t, sizeof(t), f); i++) {
        printf("          | %s", t);
        c += !strcmp(t, "12 first\n") || (strstr(t, "bytes of log lost] 12 after the fault\n") && t[0] == '[') || !strcmp(t, "12 last\n") ||
             (strstr(t, "bytes of log lost] 12 end\n") && t[0] == '[');
        if (t[0] == '[') extra += (int)(strchr(t, ']') - t) + 3;      /* the notice, and the end given to the cut line */
    }
    if (f) fclose(f);
    check("each line after a cut one begins on its own and says how much is missing", c == 4 && i == 6);
    check("asked = written + lost, and the size is what was written plus the notices", g_log_n.asked == g_log_n.written + g_log_n.lost && (long)g_log_n.written + extra == size_of(g_p) && g_log_n.lost > 0);
    check("no waiting loop: never more than two writes a line", most <= 2);

    printf("two libraries fill the same log at once\n");
    for (i = c = 0; i < 8; i++) {
        pthread_t a, b;
        int g = open(g_p, O_WRONLY | O_CREAT | O_TRUNC, 0644);
        unlink(g_o);
        ftruncate(g, CPL_LOG_MAX + 1);
        close(g);
        f_slow = 3000;
        pthread_create(&a, NULL, both, NULL); pthread_create(&b, NULL, both, NULL);
        pthread_join(a, NULL); pthread_join(b, NULL);
        f_slow = 0;
        c += size_of(g_o) == CPL_LOG_MAX + 1 && size_of(g_p) > 0 && size_of(g_p) < 4096;
    }
    printf("          %d of 8 times the full log was kept\n", c);
    check("the full log is kept, not the short one in its place", c == 8);
    check("no lock is left behind", access("/tmp/cpl_log.lock", F_OK) != 0);
    unlink(g_p); unlink(g_o);
    printf(g_bad ? "FAILED\n" : "ALL OK\n");
    return g_bad != 0;
}
