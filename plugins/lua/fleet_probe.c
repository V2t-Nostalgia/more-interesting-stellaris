// SPDX-License-Identifier: MIT
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mis/mis.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "failed: %s\n", #x); exit(1); } } while (0)
struct mis_call { mis_ref ref; int requested; };
struct mis_script_handle { int index; };
static const mis_script_handle handles[] = {{0}, {1}};
static mis_call *current;
static void (*action)(mis_call *);
static int compiled, tests, grants, errors, reject, expire;

static const mis_script_handle *claim(const mis_script *s) {
    int i = compiled++;
    CHECK(i < 2 && !strcmp(s->scope,"fleet"));
    CHECK(s->kind == (i ? MIS_EFFECT : MIS_TRIGGER));
    CHECK(!strcmp(s->text, i ? "convoy_grant = yes" : "convoy_eligible = yes"));
    return reject == i+1 ? NULL : &handles[i];
}
static void effect(const mis_word *w, void (*fn)(mis_call *)) {
    CHECK(!action && fn && compiled == 2 && !strcmp(w->name,"convoy_resupply"));
    CHECK(!strcmp(w->scopes,"fleet") && !*w->params);
    action = fn;
}
static mis_ref scope(mis_call *c) { return c->ref; }
static int alive(mis_ref r) {
    return current && current->ref.kind == r.kind && current->ref.id == r.id;
}
static int test(mis_ref r, const mis_script_handle *h) {
    CHECK(alive(r) && r.kind == 64 && h == handles);
    ++tests;
    int ok = current->requested && !grants;
    if (expire) current = NULL;
    return ok;
}
static void run(mis_ref r, const mis_script_handle *h) {
    CHECK(alive(r) && h == &handles[1] && current->requested && !grants);
    ++grants;
    action(current); // nested dispatch must do nothing
}
static void diagnostic(mis_call *c, const char *s) {
    CHECK(c && strstr(s,"main.lua")); ++errors; puts(s);
}
int main(int argc, char **argv) {
    CHECK(argc == 4);
    HMODULE dll = LoadLibraryA(argv[1]);
    CHECK(dll);
    void (*init)(const mis_host *) = (void (*)(const mis_host *))(void *)GetProcAddress(dll,"mis_plugin");
    CHECK(init);
    mis_host host = {0};
    host.abi = MIS_ABI;
    host.effect = effect;
    host.scope = scope;
    host.log = diagnostic;
    host.alive = alive;
    host.compile = claim;
    host.test = test;
    init(&host);
    CHECK(!compiled && !action);
    host.run = run;
    for (reject = 1; reject <= 2; ++reject) {
        compiled = 0;
        init(&host);
        CHECK(!action);
    }
    reject = compiled = 0;
    init(&host);
    CHECK(action && compiled == 2);
    mis_call c = {{64,0},1};
    action(&c); // no active lease
    c.ref.kind = 2;
    current = &c;
    action(&c);
    CHECK(!tests && !grants);
    c.ref.kind = 64;
    expire = !strcmp(argv[3],"expired");
    for (unsigned i = 0; i < 3; ++i) {
        c.ref.id = i;
        c.requested = i != 2;
        current = &c;
        action(&c);
        current = NULL;
    }
    printf("fleet compile=%d test=%d run=%d errors=%d\n",compiled,tests,grants,errors);
    CHECK(compiled == 2 && tests == atoi(argv[2]));
    CHECK(grants == atoi(argv[3]) && (!!errors == (!strcmp(argv[3],"error") || expire)));
    return 0;
}
