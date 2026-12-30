// As cenas dos ajustes desta edição, na tela virtual de 640 x 360 do ajc.
extern void bc_gomo(float cx, float cy, float r0, float r1, float ang, float meia, float canto, const float cor[4], float iris, float a);
extern void bc_iris(GfxRect r, float raio, float esp, float forca, float a);
static void bcCenaVidro(int op) {
  int i, sel = ajustes_vidro_tipo(), iris = ajustes_vidro_iris();
  for (i = 0; i < 6; i++) ajc_cartaz(30 + i * 100, 50, 86, 260, i, 1);
  for (i = 0; i < 3; i++) {
    float x = 60 + i * 180, y = 100, w = 160, h = 160, foco = i == sel ? 1.0f : 0.0f;
    GfxRect q = ajc_r(x, y, w, h);
    ajc_ret(x, y, w, h, 34, 0.07f, 0.08f, 0.11f, i == 0 ? 0.80f : i == 1 ? 0.22f : 0.64f);
    if (i == 0) ajc_ret(x, y, w, h, 34, 0.8f, 0.86f, 0.95f, 0.10f);
    if (i != 2) gfx_anel(q, 34.0f / h, ajc_px(i == 1 ? 3.0f : 1.4f), 1, 1, 1, (i == 1 ? 0.60f : 0.28f) * C.a);
    if (op == AJ_VIDRO_IRIS ? (iris == 1 || (iris == 0 && foco > 0.5f)) : (foco > 0.5f && iris != 2)) bc_iris(q, 34.0f / h, ajc_px(foco > 0.5f ? 6.0f : 3.0f), foco > 0.5f ? 1.0f : 0.5f, C.a);
    else if (foco > 0.5f) gfx_anel(q, 34.0f / h, ajc_px(4.0f), 1, 1, 1, 0.95f * C.a);
    ajc_barra(x + 34, y + 72, 92, foco > 0.5f ? 0.95f : 0.45f);
  }
}
static void bcCenaSegurar(void) {
  int i, v = ajustes_ok_segurar();
  for (i = 0; i < 6; i++) ajc_cartaz(30 + i * 100, 50, 86, 260, i, 0.45f);
  if (v == 2) {
    ajc_ret(330, 70, 220, 220, 22, 0.08f, 0.085f, 0.10f, 0.95f);
    ajc_cartaz(210, 80, 104, 200, 2, 1);
    for (i = 0; i < 5; i++) { if (!i) ajc_ret(342, 82, 196, 34, 17, 1, 1, 1, 0.16f); ajc_barra(362, 94 + i * 40, 110 + (i * 31) % 50, i ? 0.5f : 0.95f); }
    return;
  }
  if (v == 1) {
    for (i = -2; i <= 2; i++) {
      float a = i * 0.62f, cx = 320 + sinf(a) * 190, cy = 330 - cosf(a) * 190, d = i ? 84.0f : 104.0f;
      GfxRect q = ajc_r(cx - d * 0.5f, cy - d * 0.5f, d, d);
      ajc_ret(cx - d * 0.5f, cy - d * 0.5f, d, d, d * 0.5f, i ? 0.10f : 0.92f, i ? 0.12f : 0.94f, i ? 0.18f : 1.0f, 0.92f);
      if (!i) bc_iris(q, 0.5f, ajc_px(6), 1, C.a);
      ajc_barra(cx - 22, cy - 4, 44, i ? 0.6f : 0.0f);
    }
    return;
  }
  if (v == 3) {
    static const float CL[4] = { .885f, .905f, .955f, .95f }, ES[4] = { .03f, .032f, .045f, 1 };
    GfxRect m = ajc_r(320, 185, 1, 1);
    for (i = 6; i >= 0; i--) {
      float meia = i ? .37f : .46f, th = i ? .46f + (i - .5f) * .894f : 0;
      if (i) meia = .42f;
      bc_gomo(m.x, m.y, ajc_px(62), ajc_px(i ? 108 : 118), th, meia, ajc_px(8), i ? CL : ES, i ? 0 : .0f, C.a);
    }
    for (i = -1; i <= 1; i++) bc_gomo(m.x, m.y, ajc_px(124), ajc_px(152), i * .42f, .20f, ajc_px(7), i ? CL : ES, i ? 0 : 1, C.a);
    ajc_ret(264, 129, 112, 112, 56, 0.94f, 0.95f, 0.98f, 1);
    ajc_ret(294, 176, 52, 9, 4, 0.08f, 0.08f, 0.1f, 1); ajc_ret(302, 192, 36, 6, 3, 0.4f, 0.43f, 0.5f, 1);
    return;
  }
  ajc_ret(190, 40, 260, 280, 60, 0.08f, 0.09f, 0.12f, 0.94f);
  ajc_cartaz(284, 136, 72, 88, 2, 1);
  for (i = 0; i < 6; i++) {
    float a = (i - 0.5f) * 1.0471976f, cx = 320 + sinf(a) * 98, cy = 180 - cosf(a) * 98;
    ajc_ret(cx - 24, cy - 24, 48, 48, 24, 0.20f, 0.23f, 0.30f, 1);
    if (i == 1) bc_iris(ajc_r(cx - 24, cy - 24, 48, 48), 0.5f, ajc_px(5), 1, C.a);
    ajc_ret(cx - 7, cy - 7, 14, 14, 7, 1, 1, 1, i == 1 ? 1.0f : 0.6f);
  }
}
static int bcCena(int op) {
  if (op == AJ_VIDRO_TIPO || op == AJ_VIDRO_IRIS) { bcCenaVidro(op); return 1; }
  if (op == AJ_OK_SEGURAR) { bcCenaSegurar(); return 1; }
  return 0;
}
