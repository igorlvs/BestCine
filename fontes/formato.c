// snprintf que aceita acento e sinal fora do ASCII no FORMATO.
// O Android 7 (Fire OS 6, o do Fire TV Stick 4K) le o formato com mbrtowc e,
// na localidade "C", para no primeiro byte alto: devolve erro e o texto sai
// vazio ou cortado. "Filme · %s", "%d séries" e "‹ %s ›" sumiam na TV e
// apareciam no celular. Aqui cada trecho assim vira um caractere de controle
// antes de formatar e volta depois. Quem compila com FORTIFY chama
// __vsnprintf_chk, e esta biblioteca vem antes da libc na ordem de resolucao,
// entao o conserto vale tambem para o nucleo.
#undef _FORTIFY_SOURCE
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int bc_vsnprintf(char *dst, size_t tam, const char *fmt, va_list ap) {
  // Controles que nenhum texto usa; fora \t, \n e \r.
  static const char MARCA[] = "\1\2\3\4\5\6\7\10\13\14\16\17\20\21\22\23\24\25\26\27\30\31\32\33\34\35\36\37";
  const char *ini[sizeof MARCA], *p;
  size_t larg[sizeof MARCA], alt = 0, n = 0, k, q = 0, total = 0;
  char f2[512], curto[1024], *f = f2, *meio = curto;
  int len;
  for (p = fmt; *p; p++) if ((unsigned char)*p >= 0x80) alt++;
  if (!alt) return vsnprintf(dst, tam, fmt, ap);
  if ((size_t)(p - fmt) >= sizeof f2 && !(f = malloc((size_t)(p - fmt) + 1))) return -1;
  for (p = fmt; *p; ) {
    if ((unsigned char)*p < 0x80) { f[q++] = *p++; continue; }
    if (n == sizeof MARCA - 1) break;
    ini[n] = p;
    while ((unsigned char)*p >= 0x80) p++;
    larg[n] = (size_t)(p - ini[n]);
    f[q++] = MARCA[n++];
  }
  f[q] = 0;
  if (*p) len = vsnprintf(dst, tam, fmt, ap);   // trechos demais: como sempre foi
  else {
    va_list de_novo;
    va_copy(de_novo, ap);
    len = vsnprintf(curto, sizeof curto, f, ap);
    if (len >= (int)sizeof curto) {
      meio = malloc((size_t)len + 1);
      if (meio) vsnprintf(meio, (size_t)len + 1, f, de_novo); else len = -1;
    }
    va_end(de_novo);
    if (len >= 0) {
      for (p = meio; *p; p++) {
        const char *m = memchr(MARCA, *p, n), *de = m ? ini[m - MARCA] : p;
        size_t w = m ? larg[m - MARCA] : 1;
        for (k = 0; k < w; k++, total++) if (total + 1 < tam) dst[total] = de[k];
      }
      if (tam) dst[total < tam ? total : tam - 1] = 0;
      len = (int)total;
    }
    if (meio != curto) free(meio);
  }
  if (f != f2) free(f);
  return len;
}
#ifdef __ANDROID__
int __vsnprintf_chk(char *dst, size_t pedido, int flags, size_t cabe, const char *fmt, va_list ap) {
  (void)flags;
  if (pedido > cabe) { fprintf(stderr, "snprintf maior que o destino\n"); abort(); }
  return bc_vsnprintf(dst, pedido, fmt, ap);
}
#endif
