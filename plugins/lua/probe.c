// SPDX-License-Identifier: MIT
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mis/mis.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"failed: %s\n", #x); exit(1); } } while (0)
#include "probe_files.h"
struct mis_call { mis_ref ref; const char *value; };
static void (*run)(mis_call *);
static int (*test)(mis_call *);
static char **expected;
static int errors;
static void check(const mis_word *w, int i) {
    CHECK(!strcmp(w->name, expected[i]) && !strcmp(w->params,"message:string")
          && !strcmp(w->scopes,"planet"));
}
static void effect(const mis_word *w, void (*fn)(mis_call *)) {
    check(w,2); CHECK(!run && fn); run = fn;
}
static void trigger(const mis_word *w, int (*fn)(mis_call *)) {
    check(w,3); CHECK(!test && fn); test = fn;
}
static mis_ref scope(mis_call *c) { return c->ref; }
static const char *arg(mis_call *c, const char *key) {
    CHECK(!strcmp(key,"message")); return c->value;
}
static void diagnostic(mis_call *c, const char *s) {
    CHECK(c && strstr(s,"main.lua")); ++errors; puts(s);
}
int main(int argc, char **argv) {
    CHECK(argc == 5);
    expected = argv;
    scenario = "";
    HMODULE dll = LoadLibraryA(argv[1]);
    CHECK(dll);
    void (*init)(const mis_host *) = (void (*)(const mis_host *))(void *)GetProcAddress(dll,"mis_plugin");
    CHECK(init);
    mis_host h = {0};
    h.effect=effect; h.trigger=trigger; h.scope=scope; h.arg=arg; h.log=diagnostic;
    init(&h); CHECK(!run && !test);
    h.abi=MIS_ABI;
    init(&h); CHECK(!run && !test);
    h.read_file=snapshot;
    init(&h); CHECK(reads == 1);
    if (!strcmp(argv[4],"reject")) {
        CHECK(!run && !test);
        return 0;
    }
    CHECK(run && test);
    mis_call c = {{2,0},"dawn"};
    run(&c);
    if (!strcmp(argv[4],"error")) {
        CHECK(!test(&c) && errors); return 0;
    }
    int same = atoi(argv[4]);
    CHECK(!errors && test(&c)==same && test(&c)==same);
    c.ref.kind=4; CHECK(!test(&c)); c.ref.kind=2;
    c.value="dusk"; CHECK(test(&c)==!same);
    run(&c); CHECK(test(&c)==same);
    c.value="dawn"; CHECK(test(&c)==!same && !errors);
    c.value=NULL; run(&c); CHECK(errors==1);
    c.value="dawn"; CHECK(!test(&c));
    printf("PASS %s %s dawn=%d dusk=%d\n",argv[2],argv[3],same,!same);
    return 0;
}
