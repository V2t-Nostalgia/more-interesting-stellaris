/* SPDX-License-Identifier: MIT */
#ifndef MIS_H
#define MIS_H
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MIS_ABI 1

/* Compare both fields within a world. Planet kind is 2, country is 4.
   An id of zero can be valid. A reference does not keep an object alive. */
typedef struct { uint32_t kind, id; } mis_ref;
typedef struct mis_call mis_call;
typedef struct mis_script_handle mis_script_handle;
typedef enum { MIS_EFFECT, MIS_TRIGGER } mis_script_kind;
typedef struct {
    const char *scope;
    mis_script_kind kind;
    const char *text;
} mis_script;

typedef struct {
    const char *name;
    const char *scopes; /* Space-separated. This slice supports planet and country. */
    const char *params; /* Empty for yes/no, otherwise one level of key:value types. */
    const char *doc;
} mis_word;

/* Game thread only. Check abi before using the table. The baseline provides
   effect, trigger, scope, arg and log. All other slots are optional. Check
   each required pointer before registration, even when MIS_ABI matches.
   Register during mis_plugin. A void registration call does not confirm
   acceptance. Calls and borrowed arguments expire when the callback returns. */
typedef struct {
    uint32_t abi;
    void (*effect)(const mis_word *, void (*run)(mis_call *));
    void (*trigger)(const mis_word *, int (*test)(mis_call *));

    /* Optional. Availability depends on the configured host and its providers. */
    void (*text)(const mis_word *, const char *(*get)(mis_call *));
    void (*write)(const char *key, const char *text);
    void (*fire)(const char *on_action, mis_ref scope);

    mis_ref (*scope)(mis_call *);
    const char *(*arg)(mis_call *, const char *key); /* NULL if absent */

    /* Optional. Availability depends on the configured host and its providers. */
    const mis_script_handle *(*compile)(const mis_script *);
    int (*test)(mis_ref, const mis_script_handle *);
    void (*run)(mis_ref, const mis_script_handle *);
    double (*var)(mis_ref, const char *name);
    int (*alive)(mis_ref);
    int (*read_file)(const char *path, void (*sink)(const void *, size_t, void *), void *);

    void (*log)(mis_call *, const char *message); /* Script diagnostic in error.log. */

    /* Optional. Availability depends on the configured host and its providers. */
    void (*each_frame)(void (*fn)(void *), void *);
    void (*on_world)(void (*begin)(void), void (*end)(void));
    int (*list)(const char *directory, void (*each)(const char *, void *), void *);
    int (*present)(const char *sprite, uint32_t w, uint32_t h, const void *rgba, void **surface);
    void (*close_surface)(void *surface);
} mis_host;

#ifdef MIS_BUILD_PLUGIN
__declspec(dllexport) void mis_plugin(const mis_host *host);
#endif
#ifdef __cplusplus
}
#endif
#endif
