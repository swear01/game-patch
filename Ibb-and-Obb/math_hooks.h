/* ibbobb.exe build that the addresses in math.c belong to. */
#define EXE_STAMP 0x53e8a3c4u
#define EXE_SIZE 0x696000u
struct hook { unsigned rva; void *fn; };
struct loop { unsigned rva, end; const char *bytes; void (*go)(void); __attribute__((cdecl)) void (*fn)(int *); };
