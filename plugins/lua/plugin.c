// SPDX-License-Identifier: MIT
#define MIS_BUILD_PLUGIN
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mis/mis.h>
#include <lua.h>
#include <lauxlib.h>
#if LUA_VERSION_NUM != 504 || LUA_VERSION_RELEASE_NUM != 50409
#error Expected Lua 5.4.9
#endif

// One trusted deployment per process. The VM never sees a path or an engine pointer.
static mis_host api;
static char source[65537], names[2][64], token[256];
static size_t length;
static int ready, convoy, dispatching;
static const mis_script_handle *eligible, *grant;
extern IMAGE_DOS_HEADER __ImageBase;

static void report(mis_call *call, const char *why) {
    char message[768];
    if (!why) why = "Lua failure";
    snprintf(message, sizeof message, "%s%.700s",
             strncmp(why, "main.lua:", 9) ? "main.lua: " : "", why);
    if (call && api.log) api.log(call, message);
    else {
        OutputDebugStringA(message);
        fprintf(stderr, "%s\n", message);
    }
}

static int read_source(void) {
    static wchar_t path[32768];
    DWORD n = GetModuleFileNameW((HMODULE)&__ImageBase, path, 32768);
    if (!n || n >= 32768) return 0;
    wchar_t *leaf = wcsrchr(path, L'\\');
    if (!leaf || 32768 - (leaf - path) < 10) return 0;
    wcscpy_s(leaf + 1, 32767 - (leaf - path), L"main.lua");
    FILE *file = NULL;
    if (_wfopen_s(&file, path, L"rb")) return 0;
    length = fread(source, 1, sizeof source, file);
    int ok = !ferror(file) && length && length < sizeof source;
    fclose(file);
    return ok;
}

typedef enum { ACTION, QUERY, LOAD, FLEET } Mode;
typedef struct {
    size_t used;
    Mode mode;
    const char *arg;
    mis_ref ref;
    int passed, requested;
} Frame;

static void *limited(void *ud, void *p, size_t old, size_t size) {
    Frame *f = ud;
    size_t rest = f->used - (p ? old : 0);
    if (!size) {
        free(p);
        f->used = rest;
        return NULL;
    }
    if (size > 2097152 - rest) return NULL;
    void *q = realloc(p, size);
    if (q) f->used = rest + size;
    return q;
}

static void timeout(lua_State *L, lua_Debug *ar) {
    (void)ar;
    luaL_error(L, "instruction limit");
}

static int identifier(const char *s, size_t n) {
    return n && n < sizeof names[0] && *s >= 'a' && *s <= 'z'
        && strspn(s, "abcdefghijklmnopqrstuvwxyz0123456789_") == n;
}

// The closure pins its receiver and one opaque Lua token, never a native address.
static Frame *borrow(lua_State *L) {
    void *ud;
    lua_getallocf(L, &ud);
    Frame *f = ud;
    if (f->mode != FLEET || lua_gettop(L) != 2 ||
        !lua_rawequal(L, 1, lua_upvalueindex(1)) ||
        !lua_rawequal(L, 2, lua_upvalueindex(2)) || !api.alive(f->ref))
        luaL_error(L, "invalid fleet borrow or rule");
    return f;
}

static int fleet_test(lua_State *L) {
    Frame *f = borrow(L);
    if (f->requested) return luaL_error(L, "test after run");
    f->passed = api.test(f->ref, eligible) == 1;
    lua_pushboolean(L, f->passed);
    return 1;
}

static int fleet_run(lua_State *L) {
    Frame *f = borrow(L);
    if (!f->passed || f->requested) return luaL_error(L, "expected one eligible grant");
    f->requested = 1;
    return 0;
}

static void method(lua_State *L, const char *key, const char *name, lua_CFunction fn) {
    // Stack: function, fleet, rules, methods.
    lua_pushvalue(L, 2);
    lua_newuserdatauv(L, 1, 0);
    lua_pushvalue(L, -1);
    lua_setfield(L, 3, key);
    lua_pushcclosure(L, fn, 2);
    lua_setfield(L, 4, name);
}

static int call_fleet(lua_State *L) {
    lua_newuserdatauv(L, 1, 0);
    lua_newtable(L);
    lua_newtable(L);
    method(L, "eligible", "test", fleet_test);
    method(L, "grant", "run", fleet_run);
    lua_pushvalue(L, 4);
    lua_setfield(L, 4, "__index");
    lua_setmetatable(L, 2);
    lua_call(L, 2, 0);
    return 0;
}

// Protected by pcall, including allocations for arguments and result validation.
static int execute(lua_State *L) {
    void *ud;
    lua_getallocf(L, &ud);
    Frame *f = ud;
    if (luaL_loadbufferx(L, source, length, "@main.lua", "t")) return lua_error(L);
    lua_call(L, 0, LUA_MULTRET);
    if (lua_gettop(L) == 1 && lua_isfunction(L, 1)) {
        if (f->mode == LOAD) {
            convoy = 1;
            return 0;
        }
        if (f->mode == FLEET) return call_fleet(L);
        return luaL_error(L, "unexpected fleet entry");
    }
    if (f->mode == FLEET || lua_gettop(L) != 4)
        return luaL_error(L, "expected one fleet function or a local word pair");
    for (int i = 0; i < 2; ++i) {
        int slot = 1 + 2*i;
        size_t n;
        if (lua_type(L, slot) != LUA_TSTRING || !lua_isfunction(L, slot+1))
            return luaL_error(L, "expected effect name/function and trigger name/function");
        const char *s = lua_tolstring(L, slot, &n);
        if (!identifier(s, n)) return luaL_error(L, "invalid word name");
        if (f->mode == LOAD) memcpy(names[i], s, n+1);
        else if (strcmp(names[i], s)) return luaL_error(L, "word changed");
    }
    if (!strcmp(names[0], names[1])) return luaL_error(L, "duplicate word");
    if (f->mode == LOAD) return 0;

    lua_pushvalue(L, f->mode == ACTION ? 2 : 4);
    lua_pushliteral(L, "planet");
    lua_pushstring(L, f->arg);
    if (f->mode == QUERY) {
        if (*token) lua_pushstring(L, token);
        else lua_pushnil(L);
    }
    lua_call(L, f->mode == ACTION ? 2 : 3, 1);
    if (f->mode == QUERY) {
        if (!lua_isboolean(L, -1)) return luaL_error(L, "trigger must return boolean");
    } else {
        size_t n;
        if (lua_type(L, -1) != LUA_TSTRING) return luaL_error(L, "effect must return string");
        const char *s = lua_tolstring(L, -1, &n);
        if (!n || n >= sizeof token || memchr(s, 0, n)) return luaL_error(L, "invalid token");
        memcpy(token, s, n+1);
    }
    return 1;
}

static int invoke(Mode mode, mis_call *call) {
    Frame f = {0};
    f.mode = mode;
    if (mode == ACTION) token[0] = 0;
    if (mode == FLEET) {
        if (!ready || !call) return 0;
        f.ref = api.scope(call);
        if (f.ref.kind != 64 || f.ref.id == UINT32_MAX || !api.alive(f.ref)) return 0;
    } else if (mode != LOAD) {
        if (!ready || !call) return 0;
        mis_ref scope = api.scope(call);
        if (scope.kind != 2 || scope.id == UINT32_MAX) return 0;
        f.arg = api.arg(call, "message");
        if (!f.arg || !*f.arg || strlen(f.arg) >= sizeof token) {
            report(call, "message must be 1..255 bytes");
            return 0;
        }
    }
    lua_State *L = lua_newstate(limited, &f);
    if (!L) {
        report(call, "cannot create VM");
        return 0;
    }
    lua_sethook(L, timeout, LUA_MASKCOUNT, 50000);
    lua_pushcfunction(L, execute);
    int ok = lua_pcall(L, 0, 1, 0) == LUA_OK;
    if (!ok) report(call, lua_type(L, -1) == LUA_TSTRING ? lua_tostring(L, -1) : NULL);
    int result = ok && (mode != QUERY || lua_toboolean(L, -1));
    lua_close(L);
    if (mode == FLEET && ok && f.requested && api.alive(f.ref))
        api.run(f.ref, grant);
    return result;
}

static void effect(mis_call *call) { invoke(ACTION, call); }
static int trigger(mis_call *call) { return invoke(QUERY, call); }

static void resupply(mis_call *call) {
    if (dispatching) return;
    dispatching = 1;
    invoke(FLEET, call);
    dispatching = 0;
}

void mis_plugin(const mis_host *host) {
    if (ready || !host || host->abi != MIS_ABI || !host->effect || !host->scope) return;
    convoy = 0;
    if (!read_source()) {
        report(NULL, "missing, empty, unreadable or larger than 64 KiB");
        return;
    }
    if (!invoke(LOAD, NULL)) return;
    if (convoy) {
        static const mis_script condition = {"fleet", MIS_TRIGGER, "convoy_eligible = yes"};
        static const mis_script action = {"fleet", MIS_EFFECT, "convoy_grant = yes"};
        static const mis_word word = {"convoy_resupply", "fleet", "", "sim: Supply an eligible fleet once."};
        if (!host->compile || !host->alive || !host->test || !host->run) return;
        eligible = host->compile(&condition);
        grant = host->compile(&action);
        if (!eligible || !grant || grant == eligible) return;
        api = *host;
        ready = 1;
        api.effect(&word, resupply);
        return;
    }
    if (!host->trigger || !host->arg || !host->log) return;
    api = *host;
    ready = 1;
    const mis_word a = {names[0], "planet", "message:string", "Local demo: remember a token."};
    const mis_word q = {names[1], "planet", "message:string", "Local demo: compare a token."};
    api.effect(&a, effect);
    api.trigger(&q, trigger);
}
