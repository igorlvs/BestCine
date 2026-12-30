// Três amostras do vidro sobre a mesma arte: Fosco, Transparente e Desfocado,
// com a escolhida marcada pela borda que a pessoa escolheu.
extern void bc_iris(GfxRect r, float raio, float esp, float forca, float a);
static void bcAmostras(GfxRect r, const char *arte) {
  static const char *const N[3] = { "Fosco", "Transparente", "Desfocado" };
  int i, sel = ajustes_vidro_tipo(), iris = ajustes_vidro_iris();
  float s = ajc.s, vao = 8 * s, w = (r.w - 2 * vao) / 3, h = r.h - 26 * s;
  ajImg(arte, r, 22 * s, 1);
  for (i = 0; i < 3; i++) {
    GfxRect q = { r.x + 10 * s + i * (w - 4 * s), r.y + 16 * s, w - 12 * s, h - 22 * s };
    float raio = 18 * s / q.h;
    if (i != 1) ajcBorrada(arte, q, 18 * s, 1);
    gfx_cor(q, raio, 0.05f, 0.06f, 0.09f, i == 0 ? 0.46f : i == 1 ? 0.12f : 0.34f);
    if (i == 0) gfx_anel(q, raio, 1.2f * s, 1, 1, 1, 0.26f);
    if (i == 1) { gfx_anel(q, raio, 2.2f * s, 1, 1, 1, 0.62f); gfx_cor((GfxRect){ q.x + q.w * 0.18f, q.y + 5 * s, q.w * 0.5f, 3 * s }, 0.5f, 1, 1, 1, 0.55f); }
    if (iris == 1) bc_iris(q, raio, 2.0f * s, 0.6f, 1);
    if (i == sel) {
      if (iris != 2) bc_iris(q, raio, 3.4f * s, 1, 1);
      else gfx_anel(q, raio, 3.0f * s, 1, 1, 1, 0.95f);
    }
    { float bw = 5 * s; gfx_cor((GfxRect){ q.x + q.w * 0.5f - bw * 0.5f, q.y + q.h - 14 * s, bw, bw }, 0.5f, 1, 1, 1, i == sel ? 1.0f : 0.0f); }
  }
  ajcTxt(N[sel], 12, 1, 366, 190, 220, 0.95f);
}
