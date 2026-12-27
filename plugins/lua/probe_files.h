// SPDX-License-Identifier: MIT
// Offline probes supply one snapshot. Only the caller knows the physical filename.
#include <io.h>
#include <fcntl.h>
static const char *scenario;
static int reads;
static int snapshot(const char *path, void (*sink)(const void *, size_t, void *), void *ctx) {
    static unsigned char data[65537];
    CHECK(!strcmp(path, "mis/main.lua") && ++reads == 1);
    CHECK(_setmode(_fileno(stdin), _O_BINARY) != -1);
    size_t n = fread(data, 1, sizeof data, stdin);
    CHECK(!ferror(stdin));
    if (!strcmp(scenario, "missing")) return 0;
    if (!strcmp(scenario, "silent")) return 1;
    sink(data, n, ctx);
    if (!strcmp(scenario, "twice")) sink(data, n, ctx);
    memset(data, 0, sizeof data);
    return strcmp(scenario, "revoked") != 0;
}
