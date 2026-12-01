
 
 
 
 
 
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-variable"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>
#include <setjmp.h>
 
 
 
#include <unistd.h>
#include <fcntl.h>
extern long syscall(long number, ...);
 
int   __luc_argc = 0;
char **__luc_argv = NULL;

 
typedef struct { uint8_t a, b, c, d; uint16_t port; } lu_ip_t;
typedef struct { int *vals; int len; }                  lu_cor_t;
typedef struct { char *data; int len; }                 lu_msg_t;
typedef struct { char nic[64]; char name[64]; lu_ip_t ip; } lu_user_t;
typedef struct { void **buf; int head, tail, cap; }     lu_chan_t;
typedef struct { char name[64]; void(*cb)(void*); }    lu_event_t;

 
#define ERR_COR  1
#define ERR_IP   2
#define ERR_MEM  3
#define ERR_MSG  4
#define ERR_AUTH 5

 
typedef struct lu_exc_ctx { jmp_buf env; struct lu_exc_ctx *prev; } lu_exc_ctx_t;
static lu_exc_ctx_t *__lu_exc_stack = NULL;
static int __lu_exc_code = 0;
static const char *__lu_exc_msg = "";

static double lu_pow_num(double base, int64_t exp) {
    double result = 1.0;
    bool neg = exp < 0;
    uint64_t e = neg ? (uint64_t)(-exp) : (uint64_t)exp;
    while (e) {
        if (e & 1u) result *= base;
        base *= base;
        e >>= 1u;
    }
    return neg ? 1.0 / result : result;
}

static lu_ip_t lu_parse_ip(const char *s) {
    lu_ip_t ip = {0};
    if (sscanf(s, "%hhu.%hhu.%hhu.%hhu:%hu", &ip.a, &ip.b, &ip.c, &ip.d, &ip.port) < 4)
        sscanf(s, "%hhu.%hhu.%hhu.%hu", &ip.a, &ip.b, &ip.c, &ip.port);
    return ip;
}

static lu_cor_t lu_make_cor(int *vals, int len) {
    lu_cor_t c; c.vals = vals; c.len = len; return c;
}

static lu_user_t lu_user_new(const char *attrs) {
    lu_user_t u = {0}; strncpy(u.nic, attrs, 63); return u;
}

static void lu_log(const char *level, const char *msg) {
    const char *col = "\033[0m";
    if (!strcmp(level,"err")  || !strcmp(level,"fatal")) col="\033[31m";
    else if (!strcmp(level,"warn")) col="\033[33m";
    else if (!strcmp(level,"debug")) col="\033[36m";
    printf("%s[Lu %s]\033[0m %s\n", col, level, msg);
    if (!strcmp(level,"fatal")) exit(1);
}

static void lu_throw(int code, const char *msg) {
    __lu_exc_code = code;
    __lu_exc_msg = msg ? msg : "error";
    if (__lu_exc_stack) longjmp(__lu_exc_stack->env, 1);
    fprintf(stderr, "[Lu THROW] code=%d: %s\n", code, __lu_exc_msg);
    exit(code ? code : 1);
}

static void lu_assert(bool cond, const char *msg, int line) {
    if (!cond) {
        fprintf(stderr, "[Lu ASSERT] line %d: %s\n", line, msg);
        exit(1);
    }
}

static void lu_print_int(int64_t v)    { printf("%lld\n", (long long)v); }
static void lu_print_float(double v)   { printf("%g\n", v); }
static void lu_print_str(const char*v) { printf("%s\n", v ? v : ""); }
static void lu_print_bool(bool v)      { printf("%s\n", v?"true":"false"); }
 
static void lu_print_bytes(const uint8_t *v) {
    printf("%s\n", v ? (const char*)v : "");
}
 
 
static void lu_print_strv(volatile char *v)      { lu_print_str((const char*)v); }
static void lu_print_bytesv(volatile uint8_t *v) { lu_print_bytes((const uint8_t*)v); }
#define lu_print(x) _Generic((x), \
    int:lu_print_int, int64_t:lu_print_int,\
    long long:lu_print_int, double:lu_print_float,\
    float:lu_print_float, bool:lu_print_bool,\
    char*:lu_print_str, const char*:lu_print_str,\
    uint8_t*:lu_print_bytes, const uint8_t*:lu_print_bytes,\
    volatile char*:lu_print_strv, volatile uint8_t*:lu_print_bytesv,\
    default:lu_print_int)(x)

 
static char *lu_str_concat(const char *a, const char *b) {
    size_t la = a ? strlen(a) : 0;
    size_t lb = b ? strlen(b) : 0;
    char *out = (char*)malloc(la + lb + 1);
    if (!out) { fprintf(stderr, "[Lu MEM] out of memory\n"); exit(ERR_MEM); }
    if (la) memcpy(out, a, la);
    if (lb) memcpy(out + la, b, lb);
    out[la + lb] = '\0';
    return out;
}
 
static char *lu_str_from_int(int64_t v) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%lld", (long long)v);
    return lu_str_concat(buf, "");
}
static char *lu_str_from_float(double v) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%g", v);
    return lu_str_concat(buf, "");
}
static char *lu_str_from_bool(bool v) {
    return lu_str_concat(v ? "true" : "false", "");
}

static void lu_spawn(void (*fn)(void)) { if (fn) fn(); }

static lu_chan_t *lu_chan_new(void) {
    lu_chan_t *c = calloc(1, sizeof(lu_chan_t));
    if (!c) { fprintf(stderr, "[Lu MEM] out of memory\n"); exit(ERR_MEM); }
    c->cap = 16; c->buf = calloc(16, sizeof(void*));
    if (!c->buf) { fprintf(stderr, "[Lu MEM] out of memory\n"); exit(ERR_MEM); }
    return c;
}
static void lu_chan_send(lu_chan_t *c, void *v) {
    if (!c) return;
    c->buf[c->tail % c->cap] = v;
    c->tail++;
}
static void *lu_chan_recv(lu_chan_t *c) {
    if (!c || c->head == c->tail) return NULL;
    return c->buf[c->head++ % c->cap];
}

static lu_event_t *lu_event_new(const char *name) {
    lu_event_t *e = calloc(1, sizeof(lu_event_t));
    if (!e) { fprintf(stderr, "[Lu MEM] out of memory\n"); exit(ERR_MEM); }
    strncpy(e->name, name ? name : "", 63); return e;
}
static void lu_event_emit(lu_event_t *e, void *data) {
    if (e && e->cb) e->cb(data);
}
static void lu_event_on(lu_event_t *e, void(*cb)(void*)) {
    if (e) e->cb = cb;
}

static void __lu_trace(const char *what) {
    fprintf(stderr, "[Lu TRACE] %s\n", what);
}
static void __lu_breakpoint(int line) {
    fprintf(stderr, "[Lu BREAK] line %d\n", line);
}
static void __lu_watch(const char *var) {
    fprintf(stderr, "[Lu WATCH] %s changed\n", var);
}

 
#include <math.h>
 
 
static int64_t lu_min(int64_t a, int64_t b) { return a < b ? a : b; }
static int64_t lu_max(int64_t a, int64_t b) { return a > b ? a : b; }
static int64_t lu_abs_int(int64_t v) { return v < 0 ? -v : v; }
static double lu_abs_float(double v) { return v < 0 ? -v : v; }

 
static int lu_str_len(const char *s) { return s ? (int)strlen(s) : 0; }
static char *lu_str_upper(const char *s) {
    if (!s) return lu_str_concat("", "");
    char *out = (char*)malloc(strlen(s) + 1);
    if (!out) { exit(ERR_MEM); }
    int i;
    for (i = 0; s[i]; i++) out[i] = toupper((unsigned char)s[i]);
    out[i] = '\0';
    return out;
}
static char *lu_str_lower(const char *s) {
    if (!s) return lu_str_concat("", "");
    char *out = (char*)malloc(strlen(s) + 1);
    if (!out) { exit(ERR_MEM); }
    int i;
    for (i = 0; s[i]; i++) out[i] = tolower((unsigned char)s[i]);
    out[i] = '\0';
    return out;
}
static bool lu_str_contains(const char *hay, const char *needle) {
    if (!hay || !needle) return false;
    return strstr(hay, needle) != NULL;
}
static char *lu_str_replace(const char *s, const char *from, const char *to) {
    if (!s || !from || !to || !*from) return lu_str_concat(s ? s : "", "");
    size_t slen = strlen(s), flen = strlen(from), tlen = strlen(to);
    char *out = (char*)malloc(slen * (tlen > flen ? tlen : flen) + tlen + 1);
    if (!out) { exit(ERR_MEM); }
    size_t oi = 0;
    const char *p = s;
    while (*p) {
        if (strncmp(p, from, flen) == 0) {
            memcpy(out + oi, to, tlen); oi += tlen; p += flen;
        } else {
            out[oi++] = *p++;
        }
    }
    out[oi] = '\0';
    return out;
}

 
 
 
static int *lu_range(int n) {
    if (n < 0) n = 0;
    int *arr = (int*)malloc(sizeof(int) * (n > 0 ? n : 1));
    if (!arr) { exit(ERR_MEM); }
    for (int i = 0; i < n; i++) arr[i] = i;
    return arr;
}
 
static int lu_range_len(int n) { return n < 0 ? 0 : n; }

 
static char *lu_read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return lu_str_concat("", "");
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    rewind(f);
    char *buf = (char*)malloc(sz + 1);
    if (!buf) { fclose(f); exit(ERR_MEM); }
    size_t rd = fread(buf, 1, sz, f);
    buf[rd] = '\0';   
    fclose(f);
    return buf;
}
static void lu_write_file(const char *path, const char *content) {
    FILE *f = fopen(path, "wb");
    if (!f) return;
    fputs(content ? content : "", f);
    fclose(f);
}
static char *lu_input(const char *prompt) {
    if (prompt) { printf("%s", prompt); fflush(stdout); }
    char buf[4096];
    if (!fgets(buf, sizeof(buf), stdin)) return lu_str_concat("", "");
     
    size_t n = strlen(buf);
    if (n > 0 && buf[n-1] == '\n') buf[n-1] = '\0';
    return lu_str_concat(buf, "");
}
#define read_file(p) lu_read_file(p)
#define write_file(p,c) lu_write_file(p,c)
#define input(p) lu_input(p)

 
 
 
 
static void lu_cleanup_free(void *p) {
    void **pp = (void**)p;
    if (*pp) { free(*pp); *pp = NULL; }
}
 
typedef struct { void (*fn)(void*); void *data; } _lu_defer_t;
static void _lu_defer_run(_lu_defer_t *d) {
    if (d && d->fn) d->fn(d->data);
}
 
static void _lu_defer_free(void *p) { if (p) free(p); }
 
 
typedef struct { void* ptr; int len; } lu_slice_t;
 
typedef struct { void *ptr; int *refcount; } lu_shared_ptr;
static lu_shared_ptr lu_shared_new(void *p) {
    lu_shared_ptr sp;
    sp.ptr = p;
    sp.refcount = (int*)malloc(sizeof(int));
    if (sp.refcount) *sp.refcount = 1;
    return sp;
}
static lu_shared_ptr lu_shared_copy(lu_shared_ptr sp) {
    if (sp.refcount) (*sp.refcount)++;
    return sp;
}
static void lu_shared_cleanup(void *p) {
    lu_shared_ptr *sp = (lu_shared_ptr*)p;
    if (sp->refcount) {
        (*sp->refcount)--;
        if (*sp->refcount <= 0) {
            if (sp->ptr) free(sp->ptr);
            free(sp->refcount);
            sp->ptr = NULL;
            sp->refcount = NULL;
        }
    }
}
#define Unique(T) __attribute__((cleanup(lu_cleanup_free))) T*
#define Shared(T) __attribute__((cleanup(lu_shared_cleanup))) lu_shared_ptr
#define shared_new(T, val) lu_shared_new(({ T *_t = (T*)malloc(sizeof(T)); *_t = (val); _t; }))
#define shared_get(sp) ((sp).ptr)

 
static bool lu_cor_verify(lu_cor_t a, lu_cor_t b) {
    if (a.len != b.len) return false;
    for (int i = 0; i < a.len; i++)
        if (a.vals[i] != b.vals[i]) return false;
    return true;
}

 
static bool lu_ip_eq(lu_ip_t a, lu_ip_t b) {
    return a.a==b.a && a.b==b.b && a.c==b.c && a.d==b.d && a.port==b.port;
}
static void lu_ip_print(lu_ip_t ip) {
    printf("%d.%d.%d.%d:%d", ip.a, ip.b, ip.c, ip.d, ip.port);
}

 
static void lu_user_set_name(lu_user_t *u, const char *name) {
    if (u && name) strncpy(u->name, name, 63);
}
static void lu_user_set_ip(lu_user_t *u, lu_ip_t ip) {
    if (u) u->ip = ip;
}
static void lu_user_print(lu_user_t u) {
    printf("User{nic='%s' name='%s' ip=%d.%d.%d.%d:%d}\n",
           u.nic, u.name, u.ip.a, u.ip.b, u.ip.c, u.ip.d, u.ip.port);
}

 
static void lu_chan_grow(lu_chan_t *c) {
    int newcap = c->cap * 2;
    void **grown = realloc(c->buf, sizeof(void*) * newcap);
    if (!grown) { fprintf(stderr, "[Lu MEM] out of memory\n"); exit(ERR_MEM); }
    c->buf = grown;
    c->cap = newcap;
}
 
static void lu_chan_send_safe(lu_chan_t *c, void *v) {
    if (!c) return;
    if (c->tail - c->head >= c->cap) lu_chan_grow(c);
    c->buf[c->tail % c->cap] = v;
    c->tail++;
}


 
#pragma GCC diagnostic pop
 


typedef struct {
    uint8_t pad;
} Uout_t;

typedef struct {
    uint8_t pad;
} Uerr_t;

typedef struct {
    uint8_t pad;
} Uin_t;
static Uout_t Uout;
static Uerr_t Uerr;
static Uin_t Uin;
static char* Uendl = "\n";

 
int __uios_len(char* s);
int __uios_write(int fd, uint8_t* p, int n);
int __uios_puts(int fd, char* s);
int __uios_putc(int fd, uint8_t c);
int __uios_puti(int fd, int64_t v);
int __uios_readc(int fd);
int64_t __uios_geti(int fd);
int __uios_getline(int fd, uint8_t* p, int cap);
Uout_t* Uout_t__put_str(Uout_t* self, char* s);
Uout_t* Uout_t__put_int(Uout_t* self, int v);
Uout_t* Uout_t__put_i64(Uout_t* self, int64_t v);
Uout_t* Uout_t__put_byte(Uout_t* self, uint8_t v);
Uout_t* Uout_t__put_bool(Uout_t* self, bool v);
Uout_t* Uout_t__put_ptr(Uout_t* self, uint8_t* p);
Uout_t* Uout_t__put_bytes(Uout_t* self, uint8_t* p, int n);
Uout_t* Uout_t__put_chars(Uout_t* self, uint8_t* p);
Uout_t* Uout_t__flush(Uout_t* self);
Uerr_t* Uerr_t__put_str(Uerr_t* self, char* s);
Uerr_t* Uerr_t__put_int(Uerr_t* self, int v);
Uerr_t* Uerr_t__put_i64(Uerr_t* self, int64_t v);
Uerr_t* Uerr_t__put_byte(Uerr_t* self, uint8_t v);
Uerr_t* Uerr_t__put_bool(Uerr_t* self, bool v);
Uerr_t* Uerr_t__put_ptr(Uerr_t* self, uint8_t* p);
Uerr_t* Uerr_t__put_bytes(Uerr_t* self, uint8_t* p, int n);
Uerr_t* Uerr_t__put_chars(Uerr_t* self, uint8_t* p);
Uerr_t* Uerr_t__flush(Uerr_t* self);
Uin_t* Uin_t__get_int(Uin_t* self, int* dst);
Uin_t* Uin_t__get_i64(Uin_t* self, int64_t* dst);
Uin_t* Uin_t__get_byte(Uin_t* self, uint8_t* dst);
Uin_t* Uin_t__get_bool(Uin_t* self, bool* dst);
int Uin_t__get_line(Uin_t* self, uint8_t* dst, int cap);
int64_t fib(int64_t n);
int lu_user_main(void);
int __lu_b2i(bool b);
int __lu_pkget(int bits, int shift, int width);
int __lu_pkset(int bits, int shift, int width, int val);
bool __lu_streq(char* a, char* b);
void __lu_prbits(int val, int width);


int __uios_len(char* s) {
    int i = 0;
    while ((bool)((s[i] != 0))) {
        i = (i + 1);
    }
    return i;
}

int __uios_write(int fd, uint8_t* p, int n) {
    return syscall(1, fd, p, n);
}

int __uios_puts(int fd, char* s) {
    return syscall(1, fd, s, __uios_len(s));
}

int __uios_putc(int fd, uint8_t c) {
    uint8_t b[1];
    b[0] = c;
    return syscall(1, fd, (&b[0]), 1);
}

int __uios_puti(int fd, int64_t v) {
    uint8_t buf[24];
    int i = 24;
    bool neg = false;
    int64_t n = v;
    if ((bool)((n < 0))) {
        neg = true;
        n = (0 - n);
    }
    if ((bool)((n == 0))) {
        i = (i - 1);
        buf[i] = ((uint8_t)(48));
    }
    while ((bool)((n > 0))) {
        i = (i - 1);
        buf[i] = ((uint8_t)((48 + ((int)((n % 10))))));
        n = (n / 10);
    }
    if (neg) {
        i = (i - 1);
        buf[i] = ((uint8_t)(45));
    }
    return syscall(1, fd, (&buf[i]), (24 - i));
}

int __uios_readc(int fd) {
    uint8_t b[1];
    int r = syscall(0, fd, (&b[0]), 1);
    if ((bool)((r <= 0))) {
        return -1;
    }
    return ((int)(b[0]));
}

int64_t __uios_geti(int fd) {
    int64_t n = 0;
    bool neg = false;
    int c = __uios_readc(fd);
    while ((bool)(((bool)(((bool)(((bool)((c == 32)) || (bool)((c == 9)))) || (bool)((c == 10)))) || (bool)((c == 13))))) {
        c = __uios_readc(fd);
    }
    if ((bool)((c == 45))) {
        neg = true;
        c = __uios_readc(fd);
    }
    if ((bool)((c == 43))) {
        c = __uios_readc(fd);
    }
    while ((bool)(((bool)((c >= 48)) && (bool)((c <= 57))))) {
        n = ((n * 10) + ((int64_t)((c - 48))));
        c = __uios_readc(fd);
    }
    if (neg) {
        return (0 - n);
    }
    return n;
}

int __uios_getline(int fd, uint8_t* p, int cap) {
    int n = 0;
    uint8_t b[1];
    int r = 0;
    bool stop = false;
    while ((bool)(((bool)(!stop) && (bool)((n < (cap - 1)))))) {
        r = syscall(0, fd, (&b[0]), 1);
        if ((bool)((r <= 0))) {
            stop = true;
        } else {
            if ((bool)((b[0] == 10))) {
                stop = true;
            } else {
                if ((bool)((b[0] != 13))) {
                    p[n] = b[0];
                    n = (n + 1);
                }
            }
        }
    }
    if ((bool)((cap > 0))) {
        p[n] = ((uint8_t)(0));
    }
    return n;
}

Uout_t* Uout_t__put_str(Uout_t* self, char* s) {
    __uios_puts(1, s);
    return self;
}

Uout_t* Uout_t__put_int(Uout_t* self, int v) {
    __uios_puti(1, ((int64_t)(v)));
    return self;
}

Uout_t* Uout_t__put_i64(Uout_t* self, int64_t v) {
    __uios_puti(1, v);
    return self;
}

Uout_t* Uout_t__put_byte(Uout_t* self, uint8_t v) {
    __uios_putc(1, v);
    return self;
}

Uout_t* Uout_t__put_bool(Uout_t* self, bool v) {
    if (v) {
        __uios_puts(1, "true");
    } else {
        __uios_puts(1, "false");
    }
    return self;
}

Uout_t* Uout_t__put_ptr(Uout_t* self, uint8_t* p) {
    __uios_puts(1, "0x");
    __uios_puti(1, ((int64_t)(p)));
    return self;
}

Uout_t* Uout_t__put_bytes(Uout_t* self, uint8_t* p, int n) {
    __uios_write(1, p, n);
    return self;
}

Uout_t* Uout_t__put_chars(Uout_t* self, uint8_t* p) {
    int i = 0;
    while ((bool)((p[i] != 0))) {
        i = (i + 1);
    }
    __uios_write(1, p, i);
    return self;
}

Uout_t* Uout_t__flush(Uout_t* self) {
    return self;
}

Uerr_t* Uerr_t__put_str(Uerr_t* self, char* s) {
    __uios_puts(2, s);
    return self;
}

Uerr_t* Uerr_t__put_int(Uerr_t* self, int v) {
    __uios_puti(2, ((int64_t)(v)));
    return self;
}

Uerr_t* Uerr_t__put_i64(Uerr_t* self, int64_t v) {
    __uios_puti(2, v);
    return self;
}

Uerr_t* Uerr_t__put_byte(Uerr_t* self, uint8_t v) {
    __uios_putc(2, v);
    return self;
}

Uerr_t* Uerr_t__put_bool(Uerr_t* self, bool v) {
    if (v) {
        __uios_puts(2, "true");
    } else {
        __uios_puts(2, "false");
    }
    return self;
}

Uerr_t* Uerr_t__put_ptr(Uerr_t* self, uint8_t* p) {
    __uios_puts(2, "0x");
    __uios_puti(2, ((int64_t)(p)));
    return self;
}

Uerr_t* Uerr_t__put_bytes(Uerr_t* self, uint8_t* p, int n) {
    __uios_write(2, p, n);
    return self;
}

Uerr_t* Uerr_t__put_chars(Uerr_t* self, uint8_t* p) {
    int i = 0;
    while ((bool)((p[i] != 0))) {
        i = (i + 1);
    }
    __uios_write(2, p, i);
    return self;
}

Uerr_t* Uerr_t__flush(Uerr_t* self) {
    return self;
}

Uin_t* Uin_t__get_int(Uin_t* self, int* dst) {
    dst[0] = ((int)(__uios_geti(0)));
    return self;
}

Uin_t* Uin_t__get_i64(Uin_t* self, int64_t* dst) {
    dst[0] = __uios_geti(0);
    return self;
}

Uin_t* Uin_t__get_byte(Uin_t* self, uint8_t* dst) {
    int c = __uios_readc(0);
    if ((bool)((c < 0))) {
        dst[0] = ((uint8_t)(0));
    } else {
        dst[0] = ((uint8_t)(c));
    }
    return self;
}

Uin_t* Uin_t__get_bool(Uin_t* self, bool* dst) {
    if ((bool)((__uios_geti(0) != 0))) {
        dst[0] = true;
    } else {
        dst[0] = false;
    }
    return self;
}

int Uin_t__get_line(Uin_t* self, uint8_t* dst, int cap) {
    return __uios_getline(0, dst, cap);
}

int64_t fib(int64_t n) {
    if ((bool)((n <= 1))) {
        return n;
    }
    return (fib((n - 2)) + fib((n - 1)));
}

int lu_user_main(void) {
    int64_t n = 0;
    Uin_t__get_i64((&Uin), (&n));
    lu_print(fib(n));
    return 0;
}

int __lu_b2i(bool b) {
    if (b) {
        return 1;
    }
    return 0;
}

int __lu_pkget(int bits, int shift, int width) {
    int mask = ((1 << width) - 1);
    return ((bits >> shift) & mask);
}

int __lu_pkset(int bits, int shift, int width, int val) {
    int mask = (((1 << width) - 1) << shift);
    return ((bits & ~mask) | ((val << shift) & mask));
}

bool __lu_streq(char* a, char* b) {
    int i = 0;
    for (int _i0 = 0; _i0 < 4096; _i0++) {
        if ((bool)((a[i] != b[i]))) {
            return false;
        }
        if ((bool)((a[i] == 0))) {
            return true;
        }
        i = (i + 1);
    }
    return false;
}

void __lu_prbits(int val, int width) {
    uint8_t buf[80];
    int i = 0;
    int k = (width - 1);
    for (int _i1 = 0; _i1 < 80; _i1++) {
        if ((bool)((k < 0))) {
            break;
        }
        if ((bool)((((val >> k) & 1) != 0))) {
            buf[i] = 49;
        } else {
            buf[i] = 48;
        }
        i = (i + 1);
        k = (k - 1);
    }
    buf[i] = 0;
    lu_print(buf);
}

int main(int argc, char **argv) {
    __luc_argc = argc; __luc_argv = argv;
     
    int _lu_rc = (int)lu_user_main();
     
    return _lu_rc;
}
