#include "formato.c"
#include <assert.h>
static int f(char *d, size_t n, const char *fmt, ...) {
  va_list ap; int r; va_start(ap, fmt); r = bc_vsnprintf(d, n, fmt, ap); va_end(ap); return r;
}
int main(void) {
  char b[64], g[4000], longo[3000];
  assert(f(b, sizeof b, "\xe2\x80\xb9  %s  \xe2\x80\xba", "Só filmes") == (int)strlen("‹  Só filmes  ›") && !strcmp(b, "‹  Só filmes  ›"));
  f(b, sizeof b, "%s  ·  %s", "Família", "Só séries"); assert(!strcmp(b, "Família  ·  Só séries"));
  f(b, sizeof b, "T%d · E%d · %d%%", 2, 5, 47); assert(!strcmp(b, "T2 · E5 · 47%"));
  f(b, sizeof b, "%5.1f|%-4s|%03d", 7.25, "a", 9); assert(!strcmp(b, "  7.2|a   |009") || !strcmp(b, "  7.3|a   |009"));
  assert(f(b, 6, "é%d", 12345) == 7 && !strcmp(b, "é123"));
  assert(f(NULL, 0, "é%d", 1) == 3);
  memset(longo, 'x', sizeof longo - 1); longo[sizeof longo - 1] = 0;
  assert(f(g, sizeof g, "é%sé", longo) == 3003 && g[0] == '\xc3' && g[3002] == '\xa9');
  puts("OK: acentos e sinais no formato, corte no tamanho certo e textos longos.");
  return 0;
}
