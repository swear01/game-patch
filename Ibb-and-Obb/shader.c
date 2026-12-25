/* While playing, the game compiles its Cg shaders from source again for every object that uses them, about 6 ms
   each, and throws most of them away without ever loading them. Keep those, and hand them out
   when the game asks for the same source again. They are the programs Cg compiled, untouched. */
#include <windows.h>
#include <string.h>
#include <stdlib.h>
typedef void *(__cdecl *CREATE)(void *, int, const char *, int, const char *, const char **);
typedef void (__cdecl *USE)(void *);
typedef int (__cdecl *LOAD)(void *); /* passes on whatever it returns */
#define CG_SOURCE 4112
struct shader { struct shader *next; void *ctx, *program; int type, profile, idle; unsigned size; char key[]; };
static struct shader *shaders; static CREATE real_create; static USE real_destroy, real_destroy_context; static LOAD real_load; static CRITICAL_SECTION lock;
static int compiled, reused, loaded;
void shader_stats(int *c, int *r, int *l) { *c = compiled; *r = reused; *l = loaded; }

/* key: source, entry point and compiler arguments, each with its final zero */
static struct shader *new_key(const char *src, const char *entry, const char **args) {
  unsigned n = strlen(src) + 1, e = entry ? strlen(entry) + 1 : 0, size = n + 1 + e; const char **a; struct shader *s; char *p;
  for (a = args; a && *a; a++) size += strlen(*a) + 1;
  if (!(s = calloc(1, sizeof *s + size))) return 0;
  s->size = size; p = s->key; memcpy(p, src, n); p += n; *p++ = entry != 0; if (entry) memcpy(p, entry, e); p += e;
  for (a = args; a && *a; a++) { n = strlen(*a) + 1; memcpy(p, *a, n); p += n; }
  return s;
}
static struct shader **find(void *program) { struct shader **p = &shaders; while (*p && (*p)->program != program) p = &(*p)->next; return p; }
static void *__cdecl create(void *ctx, int type, const char *src, int profile, const char *entry, const char **args) {
  struct shader *s, *k; void *r;
  if (type != CG_SOURCE || !src || !(k = new_key(src, entry, args))) return real_create(ctx, type, src, profile, entry, args);
  EnterCriticalSection(&lock);
  for (s = shaders; s; s = s->next)
    if (s->idle && s->size == k->size && s->ctx == ctx && s->type == type && s->profile == profile && !memcmp(s->key, k->key, k->size)) break;
  if (s) { free(k); s->idle = 0; r = s->program; reused++; }
  else {
    r = real_create(ctx, type, src, profile, entry, args); compiled++;
    if (r) { k->ctx = ctx; k->type = type; k->profile = profile; k->program = r; k->next = shaders; shaders = k; } else free(k);
  }
  LeaveCriticalSection(&lock); return r;
}
static void __cdecl destroy(void *program) {
  struct shader **p;
  EnterCriticalSection(&lock);
  if (program && *(p = find(program))) (*p)->idle = 1; /* only programs that were never loaded are still listed */
  else real_destroy(program);
  LeaveCriticalSection(&lock);
}
/* From here on the game may change the program, so it is not kept. */
static int __cdecl load(void *program) {
  struct shader **p, *s; int r;
  EnterCriticalSection(&lock);
  if ((s = *(p = find(program)))) { *p = s->next; free(s); }
  loaded++; r = real_load(program);
  LeaveCriticalSection(&lock); return r;
}
static void __cdecl destroy_context(void *ctx) {
  struct shader **p = &shaders, *s;
  EnterCriticalSection(&lock);
  while ((s = *p)) if (s->ctx == ctx) { *p = s->next; free(s); } else p = &s->next;
  real_destroy_context(ctx);
  LeaveCriticalSection(&lock);
}
/* Replaces one imported function of module m; returns 0 if it is not imported. */
int hook_import(HMODULE m, const char *dll, const char *name, void *fn, void *old) {
  unsigned char *b = (unsigned char *)m; IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew); void **p, *real; DWORD o;
  DWORD rva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress; IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(b + rva);
  real = (void *)GetProcAddress(GetModuleHandleA(dll), name);
  if (!rva || !real) return 0;
  for (; d->Name; d++) if (!lstrcmpiA((char *)b + d->Name, dll)) for (p = (void **)(b + d->FirstThunk); *p; p++) if (*p == real) {
    *(void **)old = real;
    if (!VirtualProtect(p, 4, PAGE_READWRITE, &o)) return 0;
    *p = fn; VirtualProtect(p, 4, o, &o); return 1; }
  return 0;
}
int patch_shaders(HMODULE m) {
  InitializeCriticalSection(&lock);
  return hook_import(m, "cg.dll", "cgDestroyProgram", destroy, &real_destroy) && hook_import(m, "cg.dll", "cgDestroyContext", destroy_context, &real_destroy_context)
    && hook_import(m, "cgGL.dll", "cgGLLoadProgram", load, &real_load) && hook_import(m, "cg.dll", "cgCreateProgram", create, &real_create); /* last, as it needs the others */
}
