#define _POSIX_C_SOURCE 200809L
#ifdef __APPLE__
// Darwin's headers expose POSIX mkdtemp through this feature macro.
#define _DARWIN_C_SOURCE
#endif
#define HELIO_RUNTIME_DEFINE
#include "helio_host.h"
#include "helio.h"
#include "version.h"

#include <errno.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#ifndef HELIO_ROOT
#error HELIO_ROOT must be the absolute path to the Helio checkout
#endif

static const char *const support_sources[] = {
    HELIO_ROOT "/stage0/common.c", HELIO_ROOT "/stage0/parser.c",
    HELIO_ROOT "/stage0/checker.c", HELIO_ROOT "/stage0/codegen.c", HELIO_ROOT "/stage0/driver.c"
};

static HString string(const char *text) { return h_string(text, strlen(text)); }

HString h_compiler_int_text(int64_t value) { return string(format("%" PRId64, value)); }

static void io_error(const char *path, const char *message) {
    h_fail(format("%s:1:1: error: %s\n\n^", path, message));
}

static HString source_text(const char *path) {
    FILE *file = fopen(path, "rb");
    if (!file) io_error(path, "cannot open source file");
    Buffer source = {0};
    char chunk[8192];
    size_t count;
    while ((count = fread(chunk, 1, sizeof(chunk), file)) != 0) {
        if (memchr(chunk, 0, count)) {
            char *nul = memchr(chunk, 0, count);
            append(&source, "%.*s", (int)(nul - chunk), chunk);
            Program p = {.input = {path, h_string(source.data, source.len)}};
            Span span = {source.data + source.len, 0, 1, 1, &p.input};
            for (const char *ch = source.data; ch < span.data; ch++) {
                if (*ch == '\n') { span.line++; span.col = 1; }
                else span.col++;
            }
            error(&p, span, "NUL byte in source");
        }
        append(&source, "%.*s", (int)count, chunk);
    }
    if (ferror(file) || fclose(file) != 0) io_error(path, "cannot read source file");
    return h_string(source.data ? source.data : "", source.len);
}

HString h_compiler_emit(HString path, bool internal) {
    const char *filename = h_path(path);
    HString source = source_text(filename);
    Program program = {
        .input = {filename, source}, .internal = internal
    };
    Buffer output = {0};
    init_program(&program);
    parse(&program, &program.input);
    if (program.math_import.data) {
        const char *math_path = HELIO_ROOT "/stdlib/math.hlo";
        program.math = (Source){math_path, source_text(math_path)};
        install_math_builtins(&program);
        parse(&program, &program.math);
    }
    check(&program);
    generate(&program, &output);
    return h_string(output.data, output.len);
}

static int run_process(const char *const command[]) {
    fflush(NULL);
    pid_t child = fork();
    if (child < 0) {
        fprintf(stderr, "helio: fork: %s\n", strerror(errno));
        return 1;
    }
    if (!child) {
        execvp(command[0], (char *const *)command);
        fprintf(stderr, "helio: %s: %s\n", command[0], strerror(errno));
        _exit(127);
    }
    int status;
    while (waitpid(child, &status, 0) < 0) {
        if (errno != EINTR) {
            fprintf(stderr, "helio: waitpid: %s\n", strerror(errno));
            return 1;
        }
    }
    return WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
}

static char *temp_directory(const char *path, const char *output, bool run) {
    const char *base;
    if (run) {
        base = getenv("TMPDIR");
        if (!base || !*base) base = "/tmp";
    } else {
        const char *slash = strrchr(output, '/');
        base = slash ? format("%.*s/", (int)(slash - output), output) : "./";
    }
    char *directory = format("%s/helio.XXXXXX", base);
    if (!mkdtemp(directory)) io_error(path, "cannot create temporary directory");
    return directory;
}

int64_t h_compiler_native(HString source, HString path, HString output, bool run, bool internal) {
    const char *filename = h_path(path);
    const char *destination = h_path(output);
    struct stat input_status, output_status;
    if (!run && stat(filename, &input_status) == 0 && stat(destination, &output_status) == 0 &&
        input_status.st_dev == output_status.st_dev && input_status.st_ino == output_status.st_ino)
        io_error(filename, "output would overwrite the input source");
    const char *directory = temp_directory(filename, destination, run);
    const char *unit = format("%s/unit.c", directory);
    const char *executable = format("%s/program", directory);
    FILE *file = fopen(unit, "wb");
    bool written = false;
    if (file) {
        written = fwrite(source.data, 1, source.len, file) == source.len;
        if (fclose(file) != 0) written = false;
    }
    int status = 1;
    if (written) {
        const char *cc = getenv("CC");
        if (!cc || !*cc) cc = "cc";
        const char *command[24] = {
            cc, "-std=c99", "-Wall", "-Wextra", "-Werror", "-pedantic", "-I" HELIO_ROOT "/runtime",
            "-I" HELIO_ROOT "/stage0", "-o", executable, unit
        };
        size_t index = 11;
        if (internal) {
            command[index++] = "-DHELIO_HOSTED";
            command[index++] = "-DHELIO_RUNTIME_SHARED";
            command[index++] = "-DHELIO_ROOT=\"" HELIO_ROOT "\"";
            for (size_t i = 0; i < sizeof(support_sources) / sizeof(support_sources[0]); i++)
                command[index++] = support_sources[i];
        }
        command[index++] = "-lm";
        command[index] = NULL;
        status = run_process(command);
        if (status == 0 && run) {
            const char *arguments[2] = {executable, NULL};
            status = run_process(arguments);
        } else if (status != 0) {
            fprintf(stderr, "%s:1:1: error: C compiler failed (exit %d)\n\n^\n", filename, status);
            status = 1;
        } else if (rename(executable, destination) != 0) {
            fprintf(stderr, "%s:1:1: error: cannot publish output %s: %s\n\n^\n",
                    filename, destination, strerror(errno));
            status = 1;
        }
    }
    unlink(unit);
    unlink(executable);
    rmdir(directory);
    if (!written) io_error(filename, "cannot write temporary C source");
    return status;
}

int64_t h_compiler_usage(void) {
    fputs("usage: helio build <file.hlo> -o <out>\n"
          "       helio run <file.hlo>\n"
          "       helio emit-c <file.hlo>\n"
          "       helio bootstrap-check\n"
          "       helio --version\n", stderr);
    return 2;
}

int64_t h_compiler_bootstrap(void) {
    const char *command[] = {"sh", HELIO_ROOT "/tests/bootstrap.sh", NULL};
    return run_process(command);
}

HString h_compiler_version(void) {
    return string("helio " HELIO_VERSION);
}

#ifndef HELIO_HOSTED
int main(int argc, char **argv) {
    h_start(argc, argv);
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        h_print_string(h_compiler_version());
        h_newline();
        return 0;
    }
    if (argc == 2 && strcmp(argv[1], "bootstrap-check") == 0) return (int)h_compiler_bootstrap();
    bool build = argc >= 2 && strcmp(argv[1], "build") == 0;
    bool emit = argc >= 2 && strcmp(argv[1], "emit-c") == 0;
    bool run = argc >= 2 && strcmp(argv[1], "run") == 0;
    bool internal_build = build && argc == 6 && strcmp(argv[5], "--bootstrap-compiler") == 0;
    bool internal_emit = emit && argc == 4 && strcmp(argv[3], "--bootstrap-compiler") == 0;
    bool internal = internal_build || internal_emit;
    if (!(build && (argc == 5 || internal_build) && strcmp(argv[3], "-o") == 0) &&
        !((emit || run) && argc == 3) && !internal_emit) return (int)h_compiler_usage();
    HString path = string(argv[2]);
    HString source = h_compiler_emit(path, internal);
    if (emit) {
        h_print_string(source);
        return 0;
    }
    return (int)h_compiler_native(source, path, string(build ? argv[4] : ""), run, internal);
}
#endif
