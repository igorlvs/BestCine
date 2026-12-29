// Peças de vidro do guia: cores, texto e superfícies.
#define TV_BRANCO 0xf8faff
#define TV_SUB 0xb4c3d8
#define TV_MENTA 0xa0e4d9
#define TV_AZUL 0x172439
#define TV_RGB(c) (((c)>>16)&255),(((c)>>8)&255),((c)&255)
static void tvBloco(GfxRect r, float raio, unsigned c, float a) {
  gfx_cor(r, raio/r.h, ((c>>16)&255)/255.f, ((c>>8)&255)/255.f, (c&255)/255.f, a);
}
static void tvTexto(TxtEstilo estilo, const char *s, float x, float centro, float w,
                    unsigned cor, float a, int alinhar) {
  if (!s || !*s || w <= 0) return;
  TxtLinha l = txt_linha_corta(estilo, s, TV_RGB(cor), 255, w);
  txt_desenhar_alpha(l, x + (w-l.w)*alinhar*.5f, centro-l.h*.5f, a);
}
static void tvFoco(GfxRect r, float a) {
  GfxRect f = {r.x-5,r.y-5,r.w+10,r.h+10};
  gfx_anel(f, 24/f.h, 4.5f, 1,1,1,a);
}
#define TV_GELO 0xebf7ff
#define TV_TINTA 0x121316
// Vidro das peças repetidas: lê o fundo sem gastar um passe de desfoque por
// tile. Com o vidro desligado nos Ajustes, a mesma peça vira cor cheia.
static void tvVidro(GfxRect r, float raio, float dens, unsigned cor, float a) {
  if (ajustes_vidro() && !gfx_efeitos_minimos()) gfx_vidro_chip(r,raio/r.h,dens,a);
  else tvBloco(r,raio,cor,a);
}
// Os dois painéis grandes (categorias e prévia) são vidro de verdade.
static void tvFolha(GfxRect r, float raio, float a) {
  if (ajustes_vidro() && !gfx_efeitos_minimos()) gfx_vidro_folha(r,raio/r.h,a);
  else { tvBloco(r,raio,0x111a2c,a); gfx_anel(r,raio/r.h,1.5f,1,1,1,.10f*a); }
}
// A janela da prévia: moldura e vídeo usam a mesma caixa.
static GfxRect bcJanela(void) { return (GfxRect){1192+BC_LARGO, 150, 672+BC_EXTRA, 378+floorf(BC_EXTRA*.5625f)}; }
