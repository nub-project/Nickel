#ifdef _WIN32
#define _WIN32_WINNT 0x0602 // GetCurrentThreadStackLimits
#endif
#include <errno.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef _WIN32
#include <sys/resource.h>
#include <time.h>
#include <unistd.h>

extern char **environ;
#endif

#ifdef _WIN32
#include <windows.h>

#include <shellapi.h> // needs windows.h first

// Source files are UTF-8; without this a console on a legacy code page prints Ukrainian text as garbage.
__attribute__((constructor)) static void use_utf8_console(void)
{
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
}
#endif

// The pending Nickel error, or NULL. Compiled code checks it after every call that can fail.
char *nl_error;
// -1 when the pending error is a string message, otherwise the class number of the thrown object.
int64_t nl_error_tag;
// Name of each class by class number, filled in by the compiled program so an uncaught object can be named.
const char *const *nl_class_names;

static void nl_uncaught_exit(const char *message)
{
    fflush(stdout);
    fprintf(stderr, "runtime error: %s\n", message);
    exit(1);
}

void nl_uncaught(void)
{
    if (nl_error_tag < 0)
        nl_uncaught_exit(nl_error);
    char buffer[160];
    snprintf(buffer, sizeof buffer, "uncaught %s", nl_class_names[nl_error_tag]);
    nl_uncaught_exit(buffer);
}

static char *copy_string(const char *text);
static char *valid_utf8(const char *text, size_t length);

// A static string, so that throwing it needs no memory; the collector ignores pointers outside its blocks.
static char out_of_memory[] = "out of memory";

static void raise_out_of_memory(void)
{
    nl_error_tag = -1;
    nl_error = out_of_memory;
}

// For the initializers of globals, where nothing can catch an error yet.
void nl_check_uncaught(void)
{
    if (nl_error)
        nl_uncaught();
}

// Records a catchable error. The caller returns a harmless dummy value and the generated code branches away.
static void raise(const char *format, ...)
{
    char buffer[256];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof buffer, format, args);
    va_end(args);
    // A message cut to fit the buffer may end inside a character.
    char *message = valid_utf8(buffer, strlen(buffer));
    if (!message)
        return;
    nl_error_tag = -1;
    nl_error = message;
}

static char dummy_slot[16];
static char dummy_text[] = "";

// Garbage collector: mark and sweep, never moves anything. Every heap value is a block with a small header; the
// roots are the machine stack (scanned conservatively, so a word that points anywhere inside a block keeps it alive),
// the registers (spilled by setjmp), the program's global variables and the pending error.
typedef struct Block
{
    struct Block *next;
    size_t size;
    unsigned char mark;
    unsigned char refs; // the block may hold pointers to other blocks, so its words are scanned
} Block;

#define HEADER 32 // sizeof(Block) rounded up so the data stays 16-byte aligned
#define MIN_THRESHOLD ((size_t)1 << 20)

static Block *blocks;
static size_t allocated_since_gc;
static size_t live_bytes;
static size_t threshold = MIN_THRESHOLD;
static size_t heap_limit = SIZE_MAX; // of live bytes, set by NL_HEAP_LIMIT
static int gc_stress;
static char *stack_base;
int64_t nl_stack_limit; // generated code raises "stack overflow" when a frame lies below this address
static void *const *global_roots;
static int64_t global_count;

static Block **sorted;
static size_t sorted_count;
static size_t block_count, table_capacity;
static Block **mark_stack;
static size_t mark_count;

static void *block_data(Block *block)
{
    return (char *)block + HEADER;
}

static int compare_blocks(const void *a, const void *b)
{
    uintptr_t x = (uintptr_t)*(Block *const *)a, y = (uintptr_t)*(Block *const *)b;
    return x < y ? -1 : x > y;
}

// The collector reads every word of the stack, including other frames' redzones, on purpose.
#define NO_ASAN __attribute__((no_sanitize("address")))

// The words read as roots were stored as pointers or numbers; without may_alias the optimizer may move those stores.
typedef uintptr_t __attribute__((may_alias)) Word;

NO_ASAN static void scan_word(uintptr_t word)
{
    size_t low = 0, high = sorted_count;
    while (low < high)
    {
        size_t middle = (low + high) / 2;
        if ((uintptr_t)block_data(sorted[middle]) <= word)
            low = middle + 1;
        else
            high = middle;
    }
    if (low == 0)
        return;
    Block *block = sorted[low - 1];
    if (word >= (uintptr_t)block_data(block) + block->size || block->mark)
        return;
    block->mark = 1;
    if (block->refs)
        mark_stack[mark_count++] = block;
}

NO_ASAN static void scan_range(const char *from, const char *to)
{
    uintptr_t start = ((uintptr_t)from + 7) & ~(uintptr_t)7;
    for (uintptr_t at = start; at + sizeof(uintptr_t) <= (uintptr_t)to; at += sizeof(uintptr_t))
        scan_word(*(const Word *)at);
}

NO_ASAN __attribute__((noinline)) static void scan_stack(void)
{
    char marker;
    scan_range(&marker, stack_base);
}

NO_ASAN static void collect(void)
{
    if (!stack_base || !blocks)
        return;
    sorted_count = 0;
    for (Block *block = blocks; block; block = block->next)
        sorted[sorted_count++] = block;
    qsort(sorted, sorted_count, sizeof *sorted, compare_blocks);

    // setjmp alone is not enough: glibc stores the frame pointer register mangled, and optimized code may keep a
    // pointer in it.
    __builtin_unwind_init();
    jmp_buf registers;
    setjmp(registers);
    scan_stack();
    for (int64_t i = 0; i < global_count; ++i)
        scan_word(*(const Word *)global_roots[i]);
    scan_word((uintptr_t)nl_error);
    while (mark_count)
    {
        Block *block = mark_stack[--mark_count];
        scan_range(block_data(block), (char *)block_data(block) + block->size);
    }

    live_bytes = 0;
    block_count = 0;
    for (Block **link = &blocks; *link;)
    {
        Block *block = *link;
        if (block->mark)
        {
            block->mark = 0;
            live_bytes += block->size;
            ++block_count;
            link = &block->next;
        }
        else
        {
            *link = block->next;
            free(block);
        }
    }
    allocated_since_gc = 0;
    threshold = live_bytes > MIN_THRESHOLD ? live_bytes : MIN_THRESHOLD;
}

// base: the frame address of main, the top of everything the program keeps on the stack (outside Windows).
void nl_gc_init(char *base, void *const *roots, int64_t count)
{
    stack_base = base;
#ifdef _WIN32
    // The frame address on Windows x64 can sit below some of main's locals, so scan up to the top of the thread's
    // stack.
    ULONG_PTR low, high;
    GetCurrentThreadStackLimits(&low, &high);
    stack_base = (char *)high;
#endif
    global_roots = roots;
    global_count = count;
#ifdef _WIN32
    nl_stack_limit = (int64_t)low;
#else
    size_t stack_size = 8u << 20;
    struct rlimit limit;
    if (getrlimit(RLIMIT_STACK, &limit) == 0 && limit.rlim_cur != RLIM_INFINITY)
        stack_size = (size_t)limit.rlim_cur;
    // The arguments and the environment lie above the frame of main and count against the same limit.
    char *top = base;
    for (char **variable = environ; *variable; ++variable)
        if (*variable > top)
            top = *variable;
    nl_stack_limit = (int64_t)(top - stack_size);
#endif
    nl_stack_limit += 256 << 10; // room for the runtime itself when the error is raised
    const char *stress = getenv("NL_GC_STRESS");
    gc_stress = stress && stress[0] == '1';
    const char *limit_text = getenv("NL_HEAP_LIMIT");
    if (limit_text && *limit_text >= '0' && *limit_text <= '9')
        heap_limit = (size_t)strtoull(limit_text, NULL, 10);
}

void nl_gc(void)
{
    collect();
}

int64_t nl_memory_used(void)
{
    return (int64_t)live_bytes + (int64_t)allocated_since_gc;
}

// The collector's two tables grow along with the heap, so that collecting never needs memory when there is none left.
static int reserve_tables(void)
{
    if (block_count < table_capacity)
        return 1;
    size_t capacity = table_capacity ? table_capacity * 2 : 1024;
    Block **grown = realloc(sorted, capacity * sizeof *grown);
    if (!grown)
        return 0;
    sorted = grown;
    grown = realloc(mark_stack, capacity * sizeof *grown);
    if (!grown)
        return 0;
    mark_stack = grown;
    table_capacity = capacity;
    return 1;
}

static int over_limit(size_t size)
{
    size_t used = live_bytes + allocated_since_gc;
    return used > heap_limit || size > heap_limit - used;
}

// All heap values come from here. A block with refs starts zeroed and is scanned for pointers. When there is no
// memory the result is NULL and "out of memory" is pending.
static void *alloc_block(size_t size, int refs)
{
    if (gc_stress || allocated_since_gc >= threshold || over_limit(size))
        collect();
    Block *block = NULL;
    for (int attempt = 0; attempt < 2 && !block; ++attempt)
    {
        if (attempt)
            collect();
        if (!over_limit(size) && reserve_tables())
            block = refs ? calloc(1, HEADER + size) : malloc(HEADER + size);
    }
    if (!block)
    {
        raise_out_of_memory();
        return NULL;
    }
    block->next = blocks;
    block->size = size;
    block->mark = 0;
    block->refs = (unsigned char)refs;
    blocks = block;
    ++block_count;
    allocated_since_gc += size;
    return block_data(block);
}

static void *nl_alloc(size_t size)
{
    return alloc_block(size, 0);
}

static void *nl_alloc_refs(size_t size)
{
    return alloc_block(size, 1);
}

static char *copy_string(const char *text)
{
    size_t size = strlen(text) + 1;
    char *result = nl_alloc(size);
    if (result)
        memcpy(result, text, size);
    return result;
}

void nl_print_int(int64_t value)
{
    printf("%lld", (long long)value);
}

void nl_print_float(double value)
{
    printf("%.15g", value);
}

void nl_print_bool(int value)
{
    fputs(value ? "true" : "false", stdout);
}

// Writes a code point as UTF-8 and returns the number of bytes; anything that is not a code point becomes U+FFFD.
static int encode_utf8(int32_t point, char out[4])
{
    if (point < 0 || point > 0x10FFFF || (point >= 0xD800 && point <= 0xDFFF))
        point = 0xFFFD;
    if (point < 0x80)
    {
        out[0] = (char)point;
        return 1;
    }
    if (point < 0x800)
    {
        out[0] = (char)(0xC0 | point >> 6);
        out[1] = (char)(0x80 | (point & 0x3F));
        return 2;
    }
    if (point < 0x10000)
    {
        out[0] = (char)(0xE0 | point >> 12);
        out[1] = (char)(0x80 | (point >> 6 & 0x3F));
        out[2] = (char)(0x80 | (point & 0x3F));
        return 3;
    }
    out[0] = (char)(0xF0 | point >> 18);
    out[1] = (char)(0x80 | (point >> 12 & 0x3F));
    out[2] = (char)(0x80 | (point >> 6 & 0x3F));
    out[3] = (char)(0x80 | (point & 0x3F));
    return 4;
}

// Reads the code point starting at text and stores its byte count. A malformed sequence is U+FFFD of one byte.
static int32_t decode_utf8(const char *text, int *size)
{
    const unsigned char *p = (const unsigned char *)text;
    int extra = p[0] < 0x80 ? 0 : (p[0] >> 5) == 6 ? 1 : (p[0] >> 4) == 14 ? 2 : (p[0] >> 3) == 30 ? 3 : -1;
    *size = 1;
    if (extra < 0)
        return 0xFFFD;
    int32_t point = extra == 0 ? p[0] : p[0] & (0x3F >> extra);
    for (int i = 1; i <= extra; ++i)
    {
        if ((p[i] & 0xC0) != 0x80)
            return 0xFFFD;
        point = (point << 6) | (p[i] & 0x3F);
    }
    // Overlong forms, surrogates and values past the last code point.
    static const int32_t smallest[] = {0, 0x80, 0x800, 0x10000};
    if (point < smallest[extra] || (point >= 0xD800 && point <= 0xDFFF) || point > 0x10FFFF)
        return 0xFFFD;
    *size = extra + 1;
    return point;
}

static int64_t char_count(const char *text)
{
    int64_t count = 0;
    for (const unsigned char *p = (const unsigned char *)text; *p; ++p)
        count += (*p & 0xC0) != 0x80;
    return count;
}

// Byte offset of the character with the given index, or -1 when the string is shorter.
static int64_t byte_offset(const char *text, int64_t index)
{
    int64_t chars = 0;
    for (int64_t i = 0;; ++i)
    {
        int is_start = (text[i] & 0xC0) != 0x80;
        if (is_start && chars == index)
            return i;
        if (!text[i])
            return -1;
        chars += is_start;
    }
}

void nl_print_char(int value)
{
    char buffer[5];
    buffer[encode_utf8(value, buffer)] = '\0';
    fputs(buffer, stdout);
}

void nl_print_str(const char *text)
{
    fputs(text, stdout);
}

void nl_print_newline(void)
{
    putchar('\n');
}

// Replaces every malformed or NUL byte with U+FFFD so that strings are always valid UTF-8. text[length] must be NUL.
static char *valid_utf8(const char *text, size_t length)
{
    char *result = nl_alloc(length * 3 + 1);
    if (!result)
        return NULL;
    char *out = result;
    const char *end = text + length;
    while (text < end)
    {
        int size;
        int32_t point = decode_utf8(text, &size);
        if (!point || (point == 0xFFFD && size == 1))
            out += encode_utf8(0xFFFD, out);
        else
        {
            memcpy(out, text, (size_t)size);
            out += size;
        }
        text += size;
    }
    *out = '\0';
    return result;
}

#ifdef _WIN32
// A real console hands out UTF-16 through ReadConsoleW; fgets on it cannot return Cyrillic reliably.
static int read_console_line(char *buffer, size_t size)
{
    HANDLE in = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode;
    if (!GetConsoleMode(in, &mode))
        return 0;
    wchar_t wide[2048];
    DWORD count = 0;
    if (!ReadConsoleW(in, wide, 2047, &count, NULL))
        return -1;
    int bytes = WideCharToMultiByte(CP_UTF8, 0, wide, (int)count, buffer, (int)size - 1, NULL, NULL);
    buffer[bytes > 0 ? bytes : 0] = '\0';
    return count > 0 ? 1 : -1;
}
#endif

char *nl_input(void)
{
    char buffer[4096];
#ifdef _WIN32
    int console = read_console_line(buffer, sizeof buffer);
    if (console < 0)
        return copy_string("");
    if (console == 0 && !fgets(buffer, sizeof buffer, stdin))
        return copy_string("");
#else
    if (!fgets(buffer, sizeof buffer, stdin))
        return copy_string("");
#endif
    buffer[strcspn(buffer, "\r\n")] = '\0';
    return valid_utf8(buffer, strlen(buffer));
}

// A string returned by a foreign C function may be NULL, malformed or in a buffer it reuses, so it is copied.
char *nl_extern_string(const char *text)
{
    if (!text)
    {
        raise("extern function returned null");
        return dummy_text;
    }
    return valid_utf8(text, strlen(text));
}

// The program's arguments without its own name.
static char **program_args;
static int64_t program_arg_count;

#ifdef _WIN32
// The narrow argv is in the ANSI code page, so the UTF-16 command line is read instead.
void nl_args_init(int argc, char **argv)
{
    (void)argc;
    (void)argv;
    int count = 0;
    wchar_t **wide = CommandLineToArgvW(GetCommandLineW(), &count);
    if (!wide || count < 1)
        return;
    program_args = malloc((size_t)count * sizeof *program_args);
    for (int i = 1; program_args && i < count; ++i)
    {
        int size = WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, NULL, 0, NULL, NULL);
        program_args[i - 1] = malloc((size_t)size);
        if (!program_args[i - 1])
            break;
        WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, program_args[i - 1], size, NULL, NULL);
        program_arg_count = i;
    }
    LocalFree(wide);
}
#else
void nl_args_init(int argc, char **argv)
{
    program_args = argv + 1;
    program_arg_count = argc > 0 ? argc - 1 : 0;
}
#endif

int64_t nl_args_count(void)
{
    return program_arg_count;
}

char *nl_arg(int64_t index)
{
    if (index < 0 || index >= program_arg_count)
    {
        raise("argument index out of range");
        return dummy_text;
    }
    return valid_utf8(program_args[index], strlen(program_args[index]));
}

void nl_exit(int64_t code)
{
    exit((int)code);
}

#ifdef _WIN32
int64_t nl_time_millis(void)
{
    FILETIME now;
    GetSystemTimePreciseAsFileTime(&now);
    uint64_t ticks = (uint64_t)now.dwHighDateTime << 32 | now.dwLowDateTime;
    // 100 ns ticks since 1601 to milliseconds since 1970.
    return (int64_t)(ticks - 116444736000000000ULL) / 10000;
}

int64_t nl_time_monotonic_nanos(void)
{
    LARGE_INTEGER ticks, frequency;
    QueryPerformanceCounter(&ticks);
    QueryPerformanceFrequency(&frequency);
    // Split so that ticks * 1e9 cannot overflow.
    return ticks.QuadPart / frequency.QuadPart * 1000000000 +
           ticks.QuadPart % frequency.QuadPart * 1000000000 / frequency.QuadPart;
}

static void sleep_once(int64_t ms)
{
    Sleep(ms < 1000000 ? (DWORD)ms : 1000000);
}
#else
static int64_t clock_nanos(clockid_t clock)
{
    struct timespec now;
    clock_gettime(clock, &now);
    return (int64_t)now.tv_sec * 1000000000 + now.tv_nsec;
}

int64_t nl_time_millis(void)
{
    return clock_nanos(CLOCK_REALTIME) / 1000000;
}

int64_t nl_time_monotonic_nanos(void)
{
    return clock_nanos(CLOCK_MONOTONIC);
}

static void sleep_once(int64_t ms)
{
    struct timespec wait = {(time_t)(ms / 1000), (long)(ms % 1000) * 1000000};
    nanosleep(&wait, NULL);
}
#endif

// The system sleep can return early (a signal, or the Windows timer tick), so it repeats until the time has passed.
void nl_time_sleep(int64_t ms)
{
    int64_t start = nl_time_monotonic_nanos();
    for (int64_t left = ms; left > 0; left = ms - (nl_time_monotonic_nanos() - start) / 1000000)
        sleep_once(left);
}

// Open files by handle. A closed slot stays NULL and is never reused, so a stale handle cannot reach another file.
static FILE **files;
static int64_t file_count;

static void raise_path(const char *action, const char *path)
{
    const char *reason = strerror(errno);
    size_t size = strlen(action) + strlen(path) + strlen(reason) + 16;
    char *message = nl_alloc(size);
    if (!message)
        return;
    snprintf(message, size, "cannot %s '%s': %s", action, path, reason);
    nl_error_tag = -1;
    nl_error = message;
}

#ifdef _WIN32
static wchar_t *wide_path(const char *path)
{
    int length = MultiByteToWideChar(CP_UTF8, 0, path, -1, NULL, 0);
    // 0 means the text is too long for the API, which would leave an empty block to be read as a path.
    if (!length)
    {
        raise("text is too long");
        return NULL;
    }
    wchar_t *wide = nl_alloc((size_t)length * sizeof *wide);
    if (!wide)
        return NULL;
    MultiByteToWideChar(CP_UTF8, 0, path, -1, wide, length);
    return wide;
}
#endif

// Called after each test block of `nickel test`; a null error means the test passed.
void nl_test_result(const char *results, const char *name, const char *error)
{
    if (error)
        printf("FAIL %s: %s\n", name, error);
    else
        printf("PASS %s\n", name);
    fflush(stdout);
#ifdef _WIN32
    // Not wide_path: the result must be recorded even when the test left the heap full.
    wchar_t wide[4096];
    FILE *file = MultiByteToWideChar(CP_UTF8, 0, results, -1, wide, 4096) ? _wfopen(wide, L"ab") : NULL;
#else
    FILE *file = fopen(results, "ab");
#endif
    if (file)
    {
        fputc(error ? 'F' : 'P', file);
        fclose(file);
    }
}

#ifdef _WIN32
int64_t nl_env_exists(const char *name)
{
    wchar_t *wide_name = wide_path(name);
    if (!wide_name)
        return 0;
    SetLastError(ERROR_SUCCESS);
    return GetEnvironmentVariableW(wide_name, NULL, 0) != 0 || GetLastError() != ERROR_ENVVAR_NOT_FOUND;
}

char *nl_env_get(const char *name)
{
    wchar_t *wide_name = wide_path(name);
    if (!wide_name)
        return NULL;
    DWORD size = GetEnvironmentVariableW(wide_name, NULL, 0);
    if (!size)
        return copy_string("");
    wchar_t *value = nl_alloc((size_t)size * sizeof *value);
    if (!value)
        return NULL;
    int length = (int)GetEnvironmentVariableW(wide_name, value, size);
    int bytes = WideCharToMultiByte(CP_UTF8, 0, value, length, NULL, 0, NULL, NULL);
    char *result = nl_alloc((size_t)bytes + 1);
    if (!result)
        return NULL;
    WideCharToMultiByte(CP_UTF8, 0, value, length, result, bytes, NULL, NULL);
    result[bytes] = '\0';
    return result;
}
#else
int64_t nl_env_exists(const char *name)
{
    return getenv(name) != NULL;
}

char *nl_env_get(const char *name)
{
    const char *value = getenv(name);
    return value ? valid_utf8(value, strlen(value)) : copy_string("");
}
#endif

int64_t nl_file_open(const char *path, const char *mode)
{
    const char *native = strcmp(mode, "r") == 0   ? "rb"
                         : strcmp(mode, "w") == 0 ? "wb"
                         : strcmp(mode, "a") == 0 ? "ab"
                                                  : NULL;
    if (!native)
    {
        raise("invalid file mode '%s'", mode);
        return -1;
    }
#ifdef _WIN32
    wchar_t wide_mode[3] = {(wchar_t)native[0], L'b', 0};
    wchar_t *wide = wide_path(path);
    if (!wide)
        return -1;
    FILE *file = _wfopen(wide, wide_mode);
#else
    FILE *file = fopen(path, native);
#endif
    if (!file)
    {
        raise_path("open", path);
        return -1;
    }
    FILE **grown = realloc(files, (size_t)(file_count + 1) * sizeof *files);
    if (!grown)
    {
        fclose(file);
        raise_out_of_memory();
        return -1;
    }
    files = grown;
    files[file_count] = file;
    return file_count++;
}

static FILE *open_file(int64_t handle)
{
    if (handle >= 0 && handle < file_count && files[handle])
        return files[handle];
    raise("file is not open");
    return NULL;
}

static void check_stream(FILE *file, int failed, const char *action)
{
    if (!failed)
        return;
    raise("cannot %s file: %s", action, strerror(errno));
    clearerr(file);
}

// Reads to the end of the file, or through the next newline, which is not part of the result.
static char *read_text(int64_t handle, int one_line)
{
    FILE *file = open_file(handle);
    if (!file)
        return dummy_text;
    size_t length = 0, capacity = 128;
    char *data = nl_alloc(capacity);
    if (!data)
        return dummy_text;
    int c;
    while ((c = getc(file)) != EOF && !(one_line && c == '\n'))
    {
        if (length + 1 == capacity)
        {
            char *grown = nl_alloc(capacity * 2);
            if (!grown)
                return dummy_text;
            memcpy(grown, data, length);
            data = grown;
            capacity *= 2;
        }
        data[length++] = (char)c;
    }
    if (ferror(file))
    {
        check_stream(file, 1, "read");
        return dummy_text;
    }
    if (one_line && c == '\n' && length && data[length - 1] == '\r')
        --length;
    data[length] = '\0';
    return valid_utf8(data, length);
}

char *nl_file_read_line(int64_t handle)
{
    return read_text(handle, 1);
}

char *nl_file_read_all(int64_t handle)
{
    return read_text(handle, 0);
}

// 1 when nothing is left to read, which an empty result of read_line alone cannot tell.
int64_t nl_file_at_end(int64_t handle)
{
    FILE *file = open_file(handle);
    if (!file)
        return 1;
    int c = getc(file);
    if (c != EOF)
    {
        ungetc(c, file);
        return 0;
    }
    check_stream(file, ferror(file), "read");
    return 1;
}

void nl_file_write(int64_t handle, const char *text)
{
    FILE *file = open_file(handle);
    if (!file)
        return;
    size_t length = strlen(text);
    check_stream(file, fwrite(text, 1, length, file) != length, "write");
}

void nl_file_flush(int64_t handle)
{
    FILE *file = open_file(handle);
    if (file)
        check_stream(file, fflush(file) != 0, "write");
}

// Closing a closed file does nothing.
void nl_file_close(int64_t handle)
{
    if (handle >= 0 && handle < file_count && !files[handle])
        return;
    FILE *file = open_file(handle);
    if (!file)
        return;
    files[handle] = NULL;
    if (fclose(file) != 0)
        raise("cannot close file: %s", strerror(errno));
}

int64_t nl_file_exists(const char *path)
{
#ifdef _WIN32
    wchar_t *wide = wide_path(path);
    return wide && GetFileAttributesW(wide) != INVALID_FILE_ATTRIBUTES;
#else
    return access(path, F_OK) == 0;
#endif
}

void nl_file_remove(const char *path)
{
#ifdef _WIN32
    wchar_t *wide = wide_path(path);
    if (!wide)
        return;
    int failed = _wremove(wide);
#else
    int failed = remove(path);
#endif
    if (failed)
        raise_path("remove", path);
}

int64_t nl_to_int(const char *text)
{
    char *end;
    errno = 0;
    long long value = strtoll(text, &end, 10);
    if (end == text || *end != '\0' || errno == ERANGE)
    {
        raise("invalid integer '%s'", text);
        return 0;
    }
    return value;
}

double nl_to_float(const char *text)
{
    char *end;
    errno = 0;
    double value = strtod(text, &end);
    if (end == text || *end != '\0' || errno == ERANGE)
    {
        raise("invalid float '%s'", text);
        return 0;
    }
    return value;
}

char *nl_int_to_str(int64_t value)
{
    char buffer[32];
    snprintf(buffer, sizeof buffer, "%lld", (long long)value);
    return copy_string(buffer);
}

char *nl_float_to_str(double value)
{
    char buffer[64];
    snprintf(buffer, sizeof buffer, "%.15g", value);
    return copy_string(buffer);
}

char *nl_bool_to_str(int value)
{
    return copy_string(value ? "true" : "false");
}

char *nl_char_to_str(int value)
{
    char buffer[5];
    buffer[encode_utf8(value, buffer)] = '\0';
    return copy_string(buffer);
}

// Compares bytes, so order follows UTF-8 code points.
int64_t nl_str_cmp(const char *a, const char *b)
{
    int result = strcmp(a, b);
    return result < 0 ? -1 : result > 0;
}

int64_t nl_str_hash(const char *text)
{
    uint64_t h = 0xcbf29ce484222325ULL;
    for (; *text; ++text)
        h = (h ^ (unsigned char)*text) * 0x100000001b3ULL;
    return (int64_t)h;
}

// A NaN orders after every number and equals itself.
int64_t nl_float_cmp(double a, double b)
{
    if (a != a || b != b)
        return (a != a) - (b != b);
    return (a > b) - (a < b);
}

int64_t nl_float_hash(double value)
{
    if (value == 0)
        value = 0;
    else if (value != value)
        value = __builtin_nan("");
    int64_t bits;
    memcpy(&bits, &value, sizeof bits);
    return bits;
}

char *nl_str_concat(const char *a, const char *b)
{
    size_t la = strlen(a), lb = strlen(b);
    char *result = nl_alloc(la + lb + 1);
    if (!result)
        return NULL;
    memcpy(result, a, la);
    memcpy(result + la, b, lb + 1);
    return result;
}

int64_t nl_str_len(const char *text)
{
    return char_count(text);
}

int64_t nl_str_byte_len(const char *text)
{
    return (int64_t)strlen(text);
}

char *nl_substring(const char *text, int64_t start, int64_t count)
{
    int64_t length = char_count(text);
    if (start < 0 || count < 0 || start > length || count > length - start)
    {
        raise("substring out of range: start %lld, count %lld, length %lld", (long long)start, (long long)count,
              (long long)length);
        return dummy_text;
    }
    int64_t from = byte_offset(text, start);
    int64_t to = byte_offset(text, start + count);
    char *result = nl_alloc((size_t)(to - from) + 1);
    if (!result)
        return NULL;
    memcpy(result, text + from, (size_t)(to - from));
    result[to - from] = '\0';
    return result;
}

int64_t nl_index_of(const char *text, const char *needle)
{
    const char *found = strstr(text, needle);
    if (!found)
        return -1;
    int64_t index = 0;
    for (const char *p = text; p < found; ++p)
        index += (*p & 0xC0) != 0x80;
    return index;
}

int nl_starts_with(const char *text, const char *prefix)
{
    return strncmp(text, prefix, strlen(prefix)) == 0;
}

int nl_ends_with(const char *text, const char *suffix)
{
    size_t length = strlen(text), size = strlen(suffix);
    return size <= length && memcmp(text + length - size, suffix, size) == 0;
}

// The White_Space property of Unicode.
static int is_space(int32_t c)
{
    return (c >= 0x09 && c <= 0x0D) || c == 0x20 || c == 0x85 || c == 0xA0 || c == 0x1680 ||
           (c >= 0x2000 && c <= 0x200A) || c == 0x2028 || c == 0x2029 || c == 0x202F || c == 0x205F || c == 0x3000;
}

int nl_char_is_whitespace(int32_t c)
{
    return is_space(c);
}

int32_t nl_char_from_code_point(int64_t point)
{
    if (point < 0 || point > 0x10FFFF || (point >= 0xD800 && point <= 0xDFFF))
    {
        raise("%lld is not a Unicode scalar value", (long long)point);
        return 0;
    }
    return (int32_t)point;
}

char *nl_trim(const char *text)
{
    const char *start = NULL, *end = text;
    int size;
    for (const char *p = text; *p; p += size)
        if (!is_space(decode_utf8(p, &size)))
        {
            if (!start)
                start = p;
            end = p + size;
        }
    size_t length = start ? (size_t)(end - start) : 0;
    char *result = nl_alloc(length + 1);
    if (!result)
        return NULL;
    if (length)
        memcpy(result, start, length);
    result[length] = '\0';
    return result;
}

char *nl_replace(const char *text, const char *old, const char *replacement)
{
    size_t old_length = strlen(old), new_length = strlen(replacement);
    size_t count = 0;
    if (old_length)
        for (const char *p = strstr(text, old); p; p = strstr(p + old_length, old))
            ++count;
    // The size in bytes must not wrap around to a small block.
    if (count && new_length > SIZE_MAX / 4 / count)
    {
        raise_out_of_memory();
        return NULL;
    }
    char *result = nl_alloc(strlen(text) - count * old_length + count * new_length + 1);
    if (!result)
        return NULL;
    char *out = result;
    for (; count; --count)
    {
        const char *found = strstr(text, old);
        memcpy(out, text, (size_t)(found - text));
        out += found - text;
        memcpy(out, replacement, new_length);
        out += new_length;
        text = found + old_length;
    }
    strcpy(out, text);
    return result;
}

char *nl_repeat(const char *text, int64_t times)
{
    if (times < 0)
    {
        raise("repeat count must not be negative, got %lld", (long long)times);
        return dummy_text;
    }
    size_t length = strlen(text);
    if (length && (uint64_t)times > (SIZE_MAX / 4) / length)
    {
        raise("repeat result is too large: %lld times", (long long)times);
        return dummy_text;
    }
    char *result = nl_alloc(length * (size_t)times + 1);
    if (!result)
        return NULL;
    for (int64_t i = 0; i < times; ++i)
        memcpy(result + length * (size_t)i, text, length);
    result[length * (size_t)times] = '\0';
    return result;
}

// Every step-th code point from first to last maps to itself plus delta.
typedef struct
{
    int32_t first, last, step, delta;
} CaseRange;

// One-to-one mappings of Basic Latin, Latin-1, Latin Extended-A, B and Additional, Greek, Cyrillic and Armenian.
static const CaseRange upper_ranges[] = {
    {0x0061, 0x007A, 1, -32},   {0x00B5, 0x00B5, 1, 743},   {0x00E0, 0x00F6, 1, -32},  {0x00F8, 0x00FE, 1, -32},
    {0x00FF, 0x00FF, 1, 121},   {0x0101, 0x012F, 2, -1},    {0x0131, 0x0131, 1, -232}, {0x0133, 0x0137, 2, -1},
    {0x013A, 0x0148, 2, -1},    {0x014B, 0x0177, 2, -1},    {0x017A, 0x017E, 2, -1},   {0x017F, 0x017F, 1, -300},
    {0x0180, 0x0180, 1, 195},   {0x0183, 0x0185, 2, -1},    {0x0188, 0x0188, 1, -1},   {0x018C, 0x018C, 1, -1},
    {0x0192, 0x0192, 1, -1},    {0x0195, 0x0195, 1, 97},    {0x0199, 0x0199, 1, -1},   {0x019A, 0x019A, 1, 163},
    {0x019B, 0x019B, 1, 42561}, {0x019E, 0x019E, 1, 130},   {0x01A1, 0x01A5, 2, -1},   {0x01A8, 0x01A8, 1, -1},
    {0x01AD, 0x01AD, 1, -1},    {0x01B0, 0x01B0, 1, -1},    {0x01B4, 0x01B6, 2, -1},   {0x01B9, 0x01B9, 1, -1},
    {0x01BD, 0x01BD, 1, -1},    {0x01BF, 0x01BF, 1, 56},    {0x01C5, 0x01C5, 1, -1},   {0x01C6, 0x01C6, 1, -2},
    {0x01C8, 0x01C8, 1, -1},    {0x01C9, 0x01C9, 1, -2},    {0x01CB, 0x01CB, 1, -1},   {0x01CC, 0x01CC, 1, -2},
    {0x01CE, 0x01DC, 2, -1},    {0x01DD, 0x01DD, 1, -79},   {0x01DF, 0x01EF, 2, -1},   {0x01F2, 0x01F2, 1, -1},
    {0x01F3, 0x01F3, 1, -2},    {0x01F5, 0x01F5, 1, -1},    {0x01F9, 0x021F, 2, -1},   {0x0223, 0x0233, 2, -1},
    {0x023C, 0x023C, 1, -1},    {0x023F, 0x0240, 1, 10815}, {0x0242, 0x0242, 1, -1},   {0x0247, 0x024F, 2, -1},
    {0x0371, 0x0373, 2, -1},    {0x0377, 0x0377, 1, -1},    {0x037B, 0x037D, 1, 130},  {0x03AC, 0x03AC, 1, -38},
    {0x03AD, 0x03AF, 1, -37},   {0x03B1, 0x03C1, 1, -32},   {0x03C2, 0x03C2, 1, -31},  {0x03C3, 0x03CB, 1, -32},
    {0x03CC, 0x03CC, 1, -64},   {0x03CD, 0x03CE, 1, -63},   {0x03D0, 0x03D0, 1, -62},  {0x03D1, 0x03D1, 1, -57},
    {0x03D5, 0x03D5, 1, -47},   {0x03D6, 0x03D6, 1, -54},   {0x03D7, 0x03D7, 1, -8},   {0x03D9, 0x03EF, 2, -1},
    {0x03F0, 0x03F0, 1, -86},   {0x03F1, 0x03F1, 1, -80},   {0x03F2, 0x03F2, 1, 7},    {0x03F3, 0x03F3, 1, -116},
    {0x03F5, 0x03F5, 1, -96},   {0x03F8, 0x03F8, 1, -1},    {0x03FB, 0x03FB, 1, -1},   {0x0430, 0x044F, 1, -32},
    {0x0450, 0x045F, 1, -80},   {0x0461, 0x0481, 2, -1},    {0x048B, 0x04BF, 2, -1},   {0x04C2, 0x04CE, 2, -1},
    {0x04CF, 0x04CF, 1, -15},   {0x04D1, 0x04FF, 2, -1},    {0x0561, 0x0586, 1, -48},  {0x1E01, 0x1E95, 2, -1},
    {0x1E9B, 0x1E9B, 1, -59},   {0x1EA1, 0x1EFF, 2, -1},
};
static const CaseRange lower_ranges[] = {
    {0x0041, 0x005A, 1, 32},    {0x00C0, 0x00D6, 1, 32},    {0x00D8, 0x00DE, 1, 32},   {0x0100, 0x012E, 2, 1},
    {0x0132, 0x0136, 2, 1},     {0x0139, 0x0147, 2, 1},     {0x014A, 0x0176, 2, 1},    {0x0178, 0x0178, 1, -121},
    {0x0179, 0x017D, 2, 1},     {0x0181, 0x0181, 1, 210},   {0x0182, 0x0184, 2, 1},    {0x0186, 0x0186, 1, 206},
    {0x0187, 0x0187, 1, 1},     {0x0189, 0x018A, 1, 205},   {0x018B, 0x018B, 1, 1},    {0x018E, 0x018E, 1, 79},
    {0x018F, 0x018F, 1, 202},   {0x0190, 0x0190, 1, 203},   {0x0191, 0x0191, 1, 1},    {0x0193, 0x0193, 1, 205},
    {0x0194, 0x0194, 1, 207},   {0x0196, 0x0196, 1, 211},   {0x0197, 0x0197, 1, 209},  {0x0198, 0x0198, 1, 1},
    {0x019C, 0x019C, 1, 211},   {0x019D, 0x019D, 1, 213},   {0x019F, 0x019F, 1, 214},  {0x01A0, 0x01A4, 2, 1},
    {0x01A6, 0x01A6, 1, 218},   {0x01A7, 0x01A7, 1, 1},     {0x01A9, 0x01A9, 1, 218},  {0x01AC, 0x01AC, 1, 1},
    {0x01AE, 0x01AE, 1, 218},   {0x01AF, 0x01AF, 1, 1},     {0x01B1, 0x01B2, 1, 217},  {0x01B3, 0x01B5, 2, 1},
    {0x01B7, 0x01B7, 1, 219},   {0x01B8, 0x01B8, 1, 1},     {0x01BC, 0x01BC, 1, 1},    {0x01C4, 0x01C4, 1, 2},
    {0x01C5, 0x01C5, 1, 1},     {0x01C7, 0x01C7, 1, 2},     {0x01C8, 0x01C8, 1, 1},    {0x01CA, 0x01CA, 1, 2},
    {0x01CB, 0x01DB, 2, 1},     {0x01DE, 0x01EE, 2, 1},     {0x01F1, 0x01F1, 1, 2},    {0x01F2, 0x01F4, 2, 1},
    {0x01F6, 0x01F6, 1, -97},   {0x01F7, 0x01F7, 1, -56},   {0x01F8, 0x021E, 2, 1},    {0x0220, 0x0220, 1, -130},
    {0x0222, 0x0232, 2, 1},     {0x023A, 0x023A, 1, 10795}, {0x023B, 0x023B, 1, 1},    {0x023D, 0x023D, 1, -163},
    {0x023E, 0x023E, 1, 10792}, {0x0241, 0x0241, 1, 1},     {0x0243, 0x0243, 1, -195}, {0x0244, 0x0244, 1, 69},
    {0x0245, 0x0245, 1, 71},    {0x0246, 0x024E, 2, 1},     {0x0370, 0x0372, 2, 1},    {0x0376, 0x0376, 1, 1},
    {0x037F, 0x037F, 1, 116},   {0x0386, 0x0386, 1, 38},    {0x0388, 0x038A, 1, 37},   {0x038C, 0x038C, 1, 64},
    {0x038E, 0x038F, 1, 63},    {0x0391, 0x03A1, 1, 32},    {0x03A3, 0x03AB, 1, 32},   {0x03CF, 0x03CF, 1, 8},
    {0x03D8, 0x03EE, 2, 1},     {0x03F4, 0x03F4, 1, -60},   {0x03F7, 0x03F7, 1, 1},    {0x03F9, 0x03F9, 1, -7},
    {0x03FA, 0x03FA, 1, 1},     {0x03FD, 0x03FF, 1, -130},  {0x0400, 0x040F, 1, 80},   {0x0410, 0x042F, 1, 32},
    {0x0460, 0x0480, 2, 1},     {0x048A, 0x04BE, 2, 1},     {0x04C0, 0x04C0, 1, 15},   {0x04C1, 0x04CD, 2, 1},
    {0x04D0, 0x04FE, 2, 1},     {0x0531, 0x0556, 1, 48},    {0x1E00, 0x1E94, 2, 1},    {0x1E9E, 0x1E9E, 1, -7615},
    {0x1EA0, 0x1EFE, 2, 1},
};

static const CaseRange *find_case(int32_t point, const CaseRange *ranges, size_t count)
{
    for (size_t i = 0; i < count && point >= ranges[i].first; ++i)
        if (point <= ranges[i].last && (point - ranges[i].first) % ranges[i].step == 0)
            return &ranges[i];
    return NULL;
}

static char *map_case(const char *text, const CaseRange *ranges, size_t count)
{
    size_t length = strlen(text);
    // A mapping can lengthen a character from two bytes to three, never by more.
    char *result = nl_alloc(length + length / 2 + 1);
    if (!result)
        return NULL;
    char *out = result;
    while (*text)
    {
        int size;
        int32_t point = decode_utf8(text, &size);
        const CaseRange *range = find_case(point, ranges, count);
        if (range)
            point += range->delta;
        out += encode_utf8(point, out);
        text += size;
    }
    *out = '\0';
    return result;
}

char *nl_to_upper(const char *text)
{
    return map_case(text, upper_ranges, sizeof upper_ranges / sizeof *upper_ranges);
}

char *nl_to_lower(const char *text)
{
    return map_case(text, lower_ranges, sizeof lower_ranges / sizeof *lower_ranges);
}

typedef struct
{
    int32_t first, last;
} Span;

// The letters of the blocks that case mapping covers.
static const Span letter_spans[] = {
    {0x0041, 0x005A}, {0x0061, 0x007A}, {0x00AA, 0x00AA}, {0x00B5, 0x00B5}, {0x00BA, 0x00BA}, {0x00C0, 0x00D6},
    {0x00D8, 0x00F6}, {0x00F8, 0x024F}, {0x0370, 0x0374}, {0x0376, 0x0377}, {0x037A, 0x037D}, {0x037F, 0x037F},
    {0x0386, 0x0386}, {0x0388, 0x038A}, {0x038C, 0x038C}, {0x038E, 0x03A1}, {0x03A3, 0x03F5}, {0x03F7, 0x0481},
    {0x048A, 0x04FF}, {0x0531, 0x0556}, {0x0559, 0x0559}, {0x0560, 0x0588}, {0x1E00, 0x1EFF},
};

// Upper and lower case letters without a one-to-one mapping, which the case tables therefore do not show.
static const Span unmapped_upper[] = {{0x0130, 0x0130}, {0x03D2, 0x03D4}};
static const Span unmapped_lower[] = {
    {0x00DF, 0x00DF}, {0x0138, 0x0138}, {0x0149, 0x0149}, {0x018D, 0x018D}, {0x01AA, 0x01AB}, {0x01BA, 0x01BA},
    {0x01BE, 0x01BE}, {0x01F0, 0x01F0}, {0x0221, 0x0221}, {0x0234, 0x0239}, {0x0390, 0x0390}, {0x03B0, 0x03B0},
    {0x03FC, 0x03FC}, {0x0560, 0x0560}, {0x0587, 0x0588}, {0x1E96, 0x1E9A}, {0x1E9C, 0x1E9D}, {0x1E9F, 0x1E9F},
};

// The zero of every run of ten Unicode decimal digits.
static const int32_t digit_zeros[] = {
    0x0030,  0x0660,  0x06F0,  0x07C0,  0x0966,  0x09E6,  0x0A66,  0x0AE6,  0x0B66,  0x0BE6,  0x0C66,  0x0CE6,  0x0D66,
    0x0DE6,  0x0E50,  0x0ED0,  0x0F20,  0x1040,  0x1090,  0x17E0,  0x1810,  0x1946,  0x19D0,  0x1A80,  0x1A90,  0x1B50,
    0x1BB0,  0x1C40,  0x1C50,  0xA620,  0xA8D0,  0xA900,  0xA9D0,  0xA9F0,  0xAA50,  0xABF0,  0xFF10,  0x104A0, 0x10D30,
    0x10D40, 0x11066, 0x110F0, 0x11136, 0x111D0, 0x112F0, 0x11450, 0x114D0, 0x11650, 0x116C0, 0x116D0, 0x116DA, 0x11730,
    0x118E0, 0x11950, 0x11BF0, 0x11C50, 0x11D50, 0x11DA0, 0x11F50, 0x16130, 0x16A60, 0x16AC0, 0x16B50, 0x16D70, 0x1CCF0,
    0x1D7CE, 0x1D7D8, 0x1D7E2, 0x1D7EC, 0x1D7F6, 0x1E140, 0x1E2F0, 0x1E4F0, 0x1E5F1, 0x1E950, 0x1FBF0,
};

static int in_spans(int32_t point, const Span *spans, size_t count)
{
    for (size_t i = 0; i < count && point >= spans[i].first; ++i)
        if (point <= spans[i].last)
            return 1;
    return 0;
}

#define COUNT(table) (sizeof(table) / sizeof *(table))

int nl_char_is_letter(int32_t c)
{
    return in_spans(c, letter_spans, COUNT(letter_spans));
}

int nl_char_is_digit(int32_t c)
{
    for (size_t i = 0; i < COUNT(digit_zeros); ++i)
        if (c >= digit_zeros[i] && c < digit_zeros[i] + 10)
            return 1;
    return 0;
}

// A titlecase letter has both mappings and is neither upper nor lower case.
int nl_char_is_upper(int32_t c)
{
    return (find_case(c, lower_ranges, COUNT(lower_ranges)) && !find_case(c, upper_ranges, COUNT(upper_ranges))) ||
           in_spans(c, unmapped_upper, COUNT(unmapped_upper));
}

int nl_char_is_lower(int32_t c)
{
    return (find_case(c, upper_ranges, COUNT(upper_ranges)) && !find_case(c, lower_ranges, COUNT(lower_ranges))) ||
           in_spans(c, unmapped_lower, COUNT(unmapped_lower));
}

// Arrays and lists share one layout. A fixed array simply never calls push or pop.
typedef struct
{
    int64_t length;
    int64_t capacity;
    int64_t elem_size;
    int64_t kind; // 0 int, 1 float, 2 bool, 3 char, 4 string, 5 nested array or list
    char *data;
} NlList;

// Strings and nested lists hold pointers, the other element kinds are plain numbers.
static char *list_data_alloc(int64_t kind, size_t size)
{
    return kind >= 4 ? nl_alloc_refs(size) : nl_alloc(size);
}

NlList *nl_list_new(int64_t length, int64_t elem_size, int64_t kind)
{
    // The size in bytes must not wrap around to a small block.
    if ((uint64_t)length > SIZE_MAX / 4 / (uint64_t)elem_size)
    {
        raise_out_of_memory();
        return NULL;
    }
    NlList *list = nl_alloc_refs(sizeof *list);
    if (!list)
        return NULL;
    list->length = length;
    list->capacity = length;
    list->elem_size = elem_size;
    list->kind = kind;
    list->data = list_data_alloc(kind, (size_t)(length * elem_size) + 1);
    if (!list->data)
        return NULL;
    memset(list->data, 0, (size_t)(length * elem_size) + 1);
    return list;
}

void *nl_elem(NlList *list, int64_t index)
{
    if (index < 0 || index >= list->length)
    {
        raise("index %lld out of range for length %lld", (long long)index, (long long)list->length);
        return dummy_slot;
    }
    return list->data + index * list->elem_size;
}

// An empty separator splits into characters; an empty string is always one empty element.
NlList *nl_split(const char *text, const char *separator)
{
    size_t separator_length = strlen(separator);
    int64_t count = 1;
    if (separator_length)
        for (const char *p = strstr(text, separator); p; p = strstr(p + separator_length, separator))
            ++count;
    else if (*text)
        count = char_count(text);
    NlList *list = nl_list_new(count, sizeof(char *), 4);
    if (!list)
        return NULL;
    for (int64_t i = 0; i < count; ++i)
    {
        size_t length;
        if (i == count - 1)
            length = strlen(text);
        else if (separator_length)
            length = (size_t)(strstr(text, separator) - text);
        else
        {
            int size;
            decode_utf8(text, &size);
            length = (size_t)size;
        }
        char *piece = nl_alloc(length + 1);
        if (!piece)
            return NULL;
        memcpy(piece, text, length);
        piece[length] = '\0';
        ((char **)list->data)[i] = piece;
        text += length + separator_length;
    }
    return list;
}

char *nl_join(const NlList *list, const char *separator)
{
    char *const *parts = (char *const *)list->data;
    size_t separator_length = strlen(separator), total = 0;
    for (int64_t i = 0; i < list->length; ++i)
    {
        total += strlen(parts[i]) + (i ? separator_length : 0);
        if (total > SIZE_MAX / 4)
        {
            raise_out_of_memory();
            return NULL;
        }
    }
    char *result = nl_alloc(total + 1);
    if (!result)
        return NULL;
    char *out = result;
    for (int64_t i = 0; i < list->length; ++i)
    {
        if (i)
        {
            memcpy(out, separator, separator_length);
            out += separator_length;
        }
        size_t length = strlen(parts[i]);
        memcpy(out, parts[i], length);
        out += length;
    }
    *out = '\0';
    return result;
}

int64_t nl_list_len(NlList *list)
{
    return list->length;
}

void *nl_list_push(NlList *list)
{
    if (list->length == list->capacity)
    {
        if (list->capacity > INT64_MAX / 2 / list->elem_size)
        {
            raise("list is too large: %lld elements", (long long)list->length);
            return dummy_slot;
        }
        int64_t capacity = list->capacity ? list->capacity * 2 : 4;
        char *data = list_data_alloc(list->kind, (size_t)(capacity * list->elem_size));
        if (!data)
            return dummy_slot;
        memcpy(data, list->data, (size_t)(list->length * list->elem_size));
        list->data = data;
        list->capacity = capacity;
    }
    return list->data + list->length++ * list->elem_size;
}

void *nl_list_pop(NlList *list)
{
    if (list->length == 0)
    {
        raise("pop from an empty list");
        return dummy_slot;
    }
    return list->data + --list->length * list->elem_size;
}

int32_t nl_str_at(const char *text, int64_t index)
{
    int64_t offset = index < 0 ? -1 : byte_offset(text, index);
    if (offset < 0 || !text[offset])
    {
        raise("index %lld out of range for string of length %lld", (long long)index, (long long)char_count(text));
        return 0;
    }
    int size;
    return decode_utf8(text + offset, &size);
}

typedef struct
{
    char *text;
    size_t length;
    size_t capacity;
} Buffer;

static void buffer_add(Buffer *buffer, const char *text)
{
    if (!text || nl_error)
        return;
    size_t size = strlen(text);
    if (buffer->length + size + 1 > buffer->capacity)
    {
        size_t capacity = (buffer->length + size + 1) * 2;
        char *grown = nl_alloc(capacity);
        if (!grown)
            return;
        memcpy(grown, buffer->text, buffer->length);
        buffer->text = grown;
        buffer->capacity = capacity;
    }
    memcpy(buffer->text + buffer->length, text, size + 1);
    buffer->length += size;
}

static void list_to_buffer(const NlList *list, Buffer *buffer)
{
    buffer_add(buffer, "[");
    for (int64_t i = 0; i < list->length && !nl_error; ++i)
    {
        if (i)
            buffer_add(buffer, ", ");
        const char *item = list->data + i * list->elem_size;
        int64_t kind = list->kind;
        const char *target; // outlives the block below: item may point at it
        if (kind >= 10)
        {
            target = *(const char *const *)item;
            if (!target)
            {
                buffer_add(buffer, "null");
                continue;
            }
            kind -= 10;
            if (kind < 4)
                item = target; // the box holds the value; strings and nested lists are the pointer itself
            else
                item = (const char *)&target;
        }
        switch (kind)
        {
        case 0:
            buffer_add(buffer, nl_int_to_str(*(const int64_t *)item));
            break;
        case 1:
            buffer_add(buffer, nl_float_to_str(*(const double *)item));
            break;
        case 2:
            buffer_add(buffer, *item ? "true" : "false");
            break;
        case 3:
            buffer_add(buffer, "'");
            buffer_add(buffer, nl_char_to_str(*(const int32_t *)item));
            buffer_add(buffer, "'");
            break;
        case 4:
            buffer_add(buffer, "\"");
            buffer_add(buffer, *(const char *const *)item);
            buffer_add(buffer, "\"");
            break;
        default:
            list_to_buffer(*(const NlList *const *)item, buffer);
        }
    }
    buffer_add(buffer, "]");
}

char *nl_list_to_str(const NlList *list)
{
    Buffer buffer = {nl_alloc(16), 0, 16};
    if (!buffer.text)
        return NULL;
    buffer.text[0] = '\0';
    list_to_buffer(list, &buffer);
    return buffer.text;
}

void *nl_box(int64_t bits)
{
    int64_t *box = nl_alloc(sizeof *box);
    if (box)
        *box = bits;
    return box;
}

// An object is a type tag followed by 8-byte field slots, all zero until the compiled code fills them.
void *nl_object_new(int64_t size, int64_t tag)
{
    int64_t *object = nl_alloc_refs((size_t)size);
    if (!object)
        return NULL;
    memset(object, 0, (size_t)size);
    object[0] = tag;
    return object;
}
