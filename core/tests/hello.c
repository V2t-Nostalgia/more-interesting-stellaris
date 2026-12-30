/* SPDX-License-Identifier: MIT */
/* Windows x64. Only load a trusted build of the Hello example. */
#include <mis/mis.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); exit(1); \
} } while (0)

struct mis_call {
    mis_ref object;
    const char *message;
};

static void (*greet)(mis_call *);
static int (*matches)(mis_call *);
static unsigned errors;

static void declaration(const mis_word *w, const char *name) {
    CHECK(w && w->name && !strcmp(w->name, name));
    CHECK(w->scopes && !strcmp(w->scopes, "planet"));
    CHECK(w->params && !strcmp(w->params, "message:string"));
}

static void effect(const mis_word *w, void (*run)(mis_call *)) {
    declaration(w, "mis_hello");
    CHECK(run && !greet);
    greet = run;
}

static void trigger(const mis_word *w, int (*test)(mis_call *)) {
    declaration(w, "mis_is_hello");
    CHECK(test && !matches);
    matches = test;
}

static const char *arg(mis_call *c, const char *key) {
    CHECK(c && key && !strcmp(key, "message"));
    return c->message;
}

static mis_ref scope(mis_call *c) { return c->object; }

static void report(mis_call *c, const char *text) {
    CHECK(c && (!c->message || !*c->message));
    CHECK(text && !strcmp(text, "mis_hello requires a message"));
    ++errors;
}

int wmain(int argc, wchar_t **argv) {
    typedef void (*entry_fn)(const mis_host *);
    wchar_t path[32768];
    mis_host host = {0};
    char buffer[] = "world";
    mis_call first = {{2, 1}, buffer};
    mis_call same = {{2, 1}, "world"};
    mis_call other = {{2, 2}, "world"};
    mis_call country = {{4, 1}, "world"};
    CHECK(argc == 2);
    DWORD n = GetFullPathNameW(argv[1], 32768, path, NULL);
    CHECK(n && n < 32768);
    HMODULE dll = LoadLibraryExW(path, NULL,
        LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!dll) {
        fprintf(stderr, "Cannot load Hello (Windows error %lu)\n", GetLastError());
        return 1;
    }
    FARPROC address = GetProcAddress(dll, "mis_plugin");
    entry_fn entry;
    CHECK(address);
    _Static_assert(sizeof entry == sizeof address, "function pointer size");
    memcpy(&entry, &address, sizeof entry);

    host.effect = effect;
    host.trigger = trigger;
    host.scope = scope;
    host.arg = arg;
    host.log = report;
    host.abi = MIS_ABI + 1;
    entry(&host);
    CHECK(!greet && !matches && !errors);
    puts("PASS incompatible ABI: no registrations");

    host.abi = MIS_ABI;
    entry(&host);
    CHECK(greet && matches);
    puts("PASS one planet effect and one planet trigger");
    CHECK(!matches(&same));
    greet(&first);
    buffer[0] = 'W'; /* The plugin must have copied the argument. */
    CHECK(matches(&same) && matches(&same));
    CHECK(!matches(&first) && matches(&other) && !matches(&country));
    puts("PASS copied message, repeated query, new borrow accepted, different kind rejected");

    same.message = NULL;
    CHECK(!matches(&same));
    greet(&same);
    CHECK(errors == 1);
    same.message = "";
    CHECK(!matches(&same));
    greet(&same);
    same.message = "world";
    CHECK(errors == 2 && matches(&same));
    other.message = "stars";
    greet(&other);
    CHECK(matches(&other) && !matches(&same));
    other.message = "world";
    CHECK(!matches(&other) && errors == 2);
    puts("PASS missing and empty arguments, diagnostics, replacement");
    puts("PASS hello_abi");
    return 0;
}
