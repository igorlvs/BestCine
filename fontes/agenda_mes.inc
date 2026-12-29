// BestCine Vidro: o mês dividido em dois. O calendário fica num canto, num
// cartão de vidro; o resto da tela é o dia escolhido, com a arte dos episódios.
// Medidas em pixel de 1920x1080, levadas à tela virtual da Agenda por P().

typedef struct { GfxRect cal, dia; float gx, gy, cw, ch, vao, cabY, cabH; } BcMes;

// O que ainda está em movimento: o realce que desliza entre os dias, a página
// do mês e o conteúdo do dia. Tudo parte do valor que está na tela.
static struct {
  Uint32 antes;
  int mes, chave, dir;
  float x, y, vx, vy, grade, dia, painel, linha, vLinha;
} bm;

static BcMes bcMesMedir(void) {
  BcMes m;
  float x = ajustes_rail_largura_fixa() / agEscala() + P(96), dir = NV_TELA_W - P(56);
  float topo = P(178), alt = NV_TELA_H - P(44) - topo, w = (dir - x) * .405f;
  if (w > P(760)) w = P(760);
  m.cal = (GfxRect){x, topo, w, alt};
  m.dia = (GfxRect){x + w + P(28), topo, dir - x - w - P(28), alt};
  m.vao = P(8); m.cabY = topo + P(24); m.cabH = P(60);
  m.gx = x + P(26); m.gy = m.cabY + m.cabH + P(58);
  m.cw = (w - P(52) - m.vao * 6) / 7;
  m.ch = (topo + alt - P(26) - m.gy - m.vao * 5) / 6;
  return m;
}
static GfxRect bcMesCelula(const BcMes *m, int c) {
  return (GfxRect){m->gx + (c % 7) * (m->cw + m->vao), m->gy + (c / 7) * (m->ch + m->vao), m->cw, m->ch};
}
static void bcMesData(int c, char *iso, size_t tam, int *doMes) {
  char um[12]; int sem, d, a = calAno, me = calMes;
  dataIso(a, me, 1, um, sizeof um);
  sem = agenda_semana(um); if (sem < 0) sem = 0;
  d = c - sem + 1; *doMes = 1;
  if (d < 1) { if (--me < 1) { me = 12; --a; } d += diasNoMes(a, me); *doMes = 0; }
  else if (d > diasNoMes(a, me)) { d -= diasNoMes(a, me); if (++me > 12) { me = 1; ++a; } *doMes = 0; }
  dataIso(a, me, d, iso, tam);
}

static void bcMesAndar(const BcMes *m, Uint32 agora) {
  float dt = bm.antes && agora > bm.antes ? (agora - bm.antes) / 1000.0f : 0.0f;
  int novo = !bm.antes || agora - bm.antes > 400, semMov = ajustes_animacoes_reduzidas();
  int mes = calAno * 12 + calMes, chave = mes * 40 + calDia;
  GfxRect alvo = bcMesCelula(m, calCelula);
  if (dt > .05f) dt = .05f;
  bm.antes = agora ? agora : 1;
  if (mes != bm.mes) { bm.dir = mes > bm.mes ? 1 : -1; bm.grade = novo ? 1 : 0; bm.mes = mes; bm.x = alvo.x; bm.y = alvo.y; bm.vx = bm.vy = 0; }
  if (chave != bm.chave) { bm.chave = chave; bm.dia = novo ? 1 : 0; bm.linha = bm.vLinha = 0; }
  if (novo || semMov) {
    bm.x = alvo.x; bm.y = alvo.y; bm.vx = bm.vy = 0;
    bm.grade = bm.dia = 1; bm.painel = calPainel; bm.linha = calEvento;
    return;
  }
  bm.x = anim_mola2(&bm.vx, bm.x, alvo.x, dt, 26);
  bm.y = anim_mola2(&bm.vy, bm.y, alvo.y, dt, 26);
  bm.linha = anim_mola2(&bm.vLinha, bm.linha, (float)calEvento, dt, 24);
  bm.grade = anim_mola(bm.grade, 1, dt, 13);
  bm.dia = anim_mola(bm.dia, 1, dt, 12);
  bm.painel = anim_mola(bm.painel, (float)calPainel, dt, 18);
}

static void bcMesBotao(GfxRect r, const char *s, int id, float corpo) {
  int f = focoCabecalho == id, c = f ? 17 : 244;
  float w;
  if (!ctxAberto) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroCab, NULL, id, 0);
  if (f) gfx_cor(r, .5f, .957f, .973f, 1, 1);
  else if (id != AG_CAB_HOJE) {
    if (ajustes_vidro()) gfx_vidro_chip(r, .5f, .5f, 1);
    else gfx_cor(r, .5f, .141f, .149f, .173f, 1);
  }
  w = txC1(TXT_ILHA_TITULO, 40, s, c, c, c, -1, 0, corpo, r.w - P(20), 1);
  txC1(TXT_ILHA_TITULO, 40, s, c, c, c, r.x + (r.w - w) * .5f,
       r.y + (r.h - hC1(TXT_ILHA_TITULO, 40, corpo, c)) * .5f, corpo, r.w - P(20), 1);
}

static void bcMesCalendario(const BcMes *m) {
  char rot[96], cru[96], iso[12];
  float a = bm.grade, dx = (1 - a) * bm.dir * P(36), raio = P(19) / m->ch, ar, ag, ab;
  int cont[42] = {0}, prim[42], doMes[42], dias[42], hoje = -1;
  const char *h = agenda_hoje();
  ajustes_acento(&ar, &ag, &ab);
  ilhaC1(m->cal);

  snprintf(cru, sizeof cru, "%s %d", i18n(agenda_mes_nome(calMes)), calAno);
  capital(rot, sizeof rot, cru);
  bcMesBotao((GfxRect){m->cal.x + P(24), m->cabY, m->cabH, m->cabH}, "‹", AG_CAB_ANTERIOR, 34);
  bcMesBotao((GfxRect){m->cal.x + P(24) + m->cabH + P(12), m->cabY,
                       m->cal.w - 2 * (P(36) + m->cabH), m->cabH}, rot, AG_CAB_HOJE, 31);
  bcMesBotao((GfxRect){m->cal.x + m->cal.w - P(24) - m->cabH, m->cabY, m->cabH, m->cabH}, "›", AG_CAB_PROXIMO, 34);

  for (int c = 0; c < 7; c++) {
    char sem[24]; float w;
    capital(sem, sizeof sem, i18n(agenda_semana_nome(c)));
    w = txC1(TXT_AJ_SEG, 20, sem, AG_INK2, -1, 0, 19, m->cw, 1);
    txC1(TXT_AJ_SEG, 20, sem, AG_INK2, m->gx + c * (m->cw + m->vao) + (m->cw - w) * .5f, m->gy - P(36), 19, m->cw, 1);
  }
  for (int c = 0; c < 42; c++) {
    prim[c] = -1;
    bcMesData(c, iso, sizeof iso, &doMes[c]);
    dias[c] = agenda_dia(iso);
    if (h && !strcmp(h, iso)) hoje = c;
    for (int i = 0; i < agenda_n(); i++) {
      const AgItem *it = agenda_lista(i);
      if (temData(it) && !strcmp(it->dataProx, iso)) { if (!cont[c]++) prim[c] = i; }
    }
  }
  gfx_recorte(m->cal.x + P(10), m->cabY + m->cabH, m->cal.w - P(20), m->cal.y + m->cal.h - m->cabY - m->cabH);
  for (int c = 0; c < 42; c++) {
    GfxRect r = bcMesCelula(m, c);
    float al = a * (doMes[c] ? 1.0f : .38f), w;
    char num[8];
    int lum = 244;
    if (doMes[c] && !ctxAberto) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroDia, NULL, c, 0);
    r.x += dx;
    snprintf(num, sizeof num, "%d", dias[c]);
    if (cont[c]) {
      // Dia com episódio: a própria arte vira o fundo, escurecida atrás do número.
      const AgItem *it = agenda_lista(prim[c]);
      const char *u = it->fundo[0] ? it->fundo : it->poster;
      GLuint t = u[0] ? tex_obter_larg(u, r.w * 1.6f) : 0;
      gfx_cor(r, raio, ar * .35f, ag * .35f, ab * .35f, .8f * al);
      if (t) {
        gfx_tex_aspect_atual = tex_aspecto(u);
        gfx_card_forcar_cover_atual = 1;
        gfx_rect(r, t, GFX_CARD, 0, 0, 0, raio, 0, 0, 0, al);
        gfx_card_forcar_cover_atual = 0;
        gfx_tex_aspect_atual = 0;
        gfx_cor(r, raio, .027f, .039f, .082f, .42f * al);
      }
      gfx_vidro_borda(r, raio, .6f * al);
    } else if (doMes[c]) gfx_cor(r, raio, 1, 1, 1, .045f * al);
    if (c == hoje) {
      // Hoje: um disco cheio atrás do número, para não depender só da cor.
      float d = P(46);
      gfx_cor((GfxRect){r.x + (r.w - d) * .5f, r.y + (r.h - d) * .5f - (cont[c] ? P(8) : 0), d, d}, .5f, .922f, .969f, 1, al);
      lum = 17;
    }
    w = txC1(TXT_ILHA_TITULO, 40, num, lum, lum, lum, -1, 0, 27, r.w, 1);
    txC1(TXT_ILHA_TITULO, 40, num, lum, lum, lum, r.x + (r.w - w) * .5f,
         r.y + (r.h - hC1(TXT_ILHA_TITULO, 40, 27, lum)) * .5f - (cont[c] ? P(8) : 0), 27, r.w, al);
    if (cont[c]) {
      int n = cont[c] > 4 ? 4 : cont[c];
      float p = P(7), passo = P(12), x = r.x + (r.w - p - (n - 1) * passo) * .5f;
      for (int i = 0; i < n; i++) gfx_cor((GfxRect){x + i * passo, r.y + r.h - P(18), p, p}, .5f, 1, 1, 1, al);
    }
  }
  { // O dia escolhido: o realce desliza. Com o foco no painel, vira só contorno.
    GfxRect r = {bm.x + dx, bm.y, m->cw, m->ch};
    float f = focoCabecalho ? 0 : 1 - bm.painel;
    float cresce = P(5) * f;
    r = (GfxRect){r.x - cresce, r.y - cresce, r.w + cresce * 2, r.h + cresce * 2};
    if (ajustes_vidro() && f > .01f) gfx_vidro_foco(r, raio, f * a, 1);
    gfx_anel(r, raio, P(f > .5f ? 4 : 2), .957f, .973f, 1, (.55f + .45f * f) * a);
  }
  gfx_sem_recorte();
}

// Um episódio. `h` grande = a arte em cima, para o dia que tem só um.
static void bcMesEvento(GfxRect r, const AgItem *it, float f, int unico, float a) {
  char ep[220], apoio[240], marco[64];
  float raio = P(24) / r.h, tx, ty, tw;
  if (ajustes_vidro()) gfx_vidro_chip(r, raio, .35f + .35f * f, a);
  else gfx_cor(r, raio, .10f, .108f, .125f, a);
  if (f > .01f) {
    if (ajustes_vidro()) gfx_vidro_foco(r, raio, f * a, 1);
    gfx_anel(r, raio, P(4), .957f, .973f, 1, f * a);
  }
  linhaEpisodio(it, ep, sizeof ep);
  agenda_apoio(it, apoio, sizeof apoio);
  marco[0] = 0; agenda_marco(it, marco, sizeof marco);
  if (unico) {
    float ah = r.h - P(24) - P(212);
    GfxRect art = {r.x + P(12), r.y + P(12), r.w - P(24), ah};
    gfx_card_forcar_cover_atual = 1;
    arteItem(art, it, P(16), a);
    gfx_card_forcar_cover_atual = 0;
    if (marco[0]) seloC1(marco, art.x + P(20), art.y + P(20), 1, a, 1);
    tx = r.x + P(32); ty = art.y + art.h + P(20); tw = r.w - P(64);
    txC1(TXT_ILHA_TITULO, 40, it->titulo[0] ? it->titulo : i18n("Série"), AG_INK, tx, ty, 38, tw, a);
    ty += hC1(TXT_ILHA_TITULO, 40, 38, 244) + P(4);
    txC1(TXT_V2_24, 24, ep, AG_INK, tx, ty, 23, tw, a);
    ty += hC1(TXT_V2_24, 24, 23, 244) + P(8);
    if (it->sinopse[0]) blocoC1(TXT_AJ_ESTADO, 18, it->sinopse, tx, ty, 20, tw, 29, 2, AG_INK2, a);
    else if (apoio[0]) txC1(TXT_V2_24, 24, apoio, AG_INK2, tx, ty, 21, tw, a);
    return;
  }
  { float ah = r.h - P(24), aw = ah * 16 / 9, alt;
    float h1 = hC1(TXT_ILHA_TITULO, 40, 29, 244), h2 = hC1(TXT_V2_24, 24, 22, 244), h3 = hC1(TXT_V2_24, 24, 20, 179);
    if (aw > r.w * .42f) aw = r.w * .42f;
    arteItem((GfxRect){r.x + P(12), r.y + P(12), aw, ah}, it, P(16), a);
    tx = r.x + P(12) + aw + P(26); tw = r.x + r.w - P(28) - tx;
    alt = h1 + P(6) + h2 + (apoio[0] ? P(6) + h3 : 0);
    ty = r.y + (r.h - alt) * .5f;
    txC1(TXT_ILHA_TITULO, 40, it->titulo[0] ? it->titulo : i18n("Série"), AG_INK, tx, ty, 29, tw, a);
    ty += h1 + P(6);
    txC1(TXT_V2_24, 24, ep, AG_INK, tx, ty, 22, tw, a);
    ty += h2 + P(6);
    if (apoio[0]) txC1(TXT_V2_24, 24, apoio, AG_INK2, tx, ty, 20, tw, a); }
}

static void bcMesDia(const BcMes *m) {
  static const char *SEMANA[] = {"domingo", "segunda-feira", "terça-feira", "quarta-feira",
                                 "quinta-feira", "sexta-feira", "sábado"};
  GfxRect p = m->dia, area;
  int idx[AG_MAX], n = eventosDoDia(idx, AG_MAX), sem;
  char iso[12], buf[160], cru[96], falta[64];
  float a = bm.dia, desce = (1 - a) * P(14), x = p.x + P(32), nw, w = p.w - P(64);
  if (n > AG_MAX) n = AG_MAX;
  dataSelecionada(iso, sizeof iso);
  sem = agenda_semana(iso); if (sem < 0) sem = 0;
  ilhaC1(p);

  // O cabeçalho do dia: o número grande e, ao lado, semana e mês.
  snprintf(buf, sizeof buf, "%d", calDia);
  nw = txC1(TXT_TITULO2, 57, buf, AG_INK, x, p.y + P(20), 76, w, a);
  capital(buf, sizeof buf, i18n(SEMANA[sem]));
  txC1(TXT_ILHA_TITULO, 40, buf, AG_INK, x + nw + P(20), p.y + P(30), 30, w - nw - P(20), a);
  falta[0] = 0;
  if (agenda_dias(iso) >= 0) agenda_falta(iso, falta, sizeof falta);
  snprintf(cru, sizeof cru, "%s", idioma_mes_data(calMes, agenda_mes_nome(calMes)));
  if (falta[0]) snprintf(buf, sizeof buf, "%s, %s", cru, falta);
  else snprintf(buf, sizeof buf, "%s", cru);
  txC1(TXT_V2_24, 24, buf, AG_INK2, x + nw + P(20), p.y + P(70), 23, w - nw - P(20), a);
  if (n > 0) {
    float cw;
    snprintf(buf, sizeof buf, i18n(n == 1 ? "%d episódio" : "%d episódios"), n);
    cw = txC1(TXT_V2_24, 24, buf, AG_INK2, -1, 0, 22, P(300), 1);
    txC1(TXT_V2_24, 24, buf, AG_INK2, p.x + p.w - P(32) - cw, p.y + P(50), 22, P(300), a);
  }
  area = (GfxRect){p.x + P(24), p.y + P(132), p.w - P(48), p.h - P(156)};

  if (!n) {
    int prox = proximoComEvento();
    const AgItem *it = agenda_lista(prox);
    float y = area.y + P(24) + desce;
    if (agenda_atualizando() && prox < 0) snprintf(buf, sizeof buf, "%s", i18n("Buscando as datas das suas séries"));
    else snprintf(buf, sizeof buf, "%s", i18n("Nenhum episódio neste dia"));
    txC1(TXT_ILHA_TITULO, 40, buf, AG_INK, x, y, 32, w, a);
    y += P(52);
    if (prox < 0 || !it) {
      blocoC1(TXT_V2_24, 24, i18n("Salve uma série ou comece a assistir para ela aparecer aqui"), x, y, 23, w, 33, 2, AG_INK2, a);
      return;
    }
    snprintf(buf, sizeof buf, i18n("Aperte OK para ir ao mais próximo: %d de %s"), agenda_dia(it->dataProx),
             idioma_mes_data(agenda_mes(it->dataProx), agenda_mes_nome(agenda_mes(it->dataProx))));
    txC1(TXT_V2_24, 24, buf, AG_INK2, x, y, 23, w, a);
    y += P(60);
    bcMesEvento((GfxRect){area.x, y, area.w, P(170)}, it, 0, 0, a * .8f);
    return;
  }
  if (n == 1) {
    GfxRect r = {area.x, area.y + desce, area.w, area.h};
    if (!ctxAberto) ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroEvento, NULL, 0, 0);
    bcMesEvento(r, agenda_lista(idx[0]), focoCabecalho ? 0 : bm.painel, 1, a);
    return;
  }
  { float vao = P(14), h = (area.h - vao * (n - 1)) / n, passo, rola, fim;
    if (h > P(210)) h = P(210);
    if (h < P(158)) h = P(158);
    passo = h + vao;
    fim = passo * n - vao - area.h; if (fim < 0) fim = 0;
    rola = bm.linha * passo - (area.h - h) * .5f;
    if (rola > fim) rola = fim;
    if (rola < 0) rola = 0;
    gfx_recorte(p.x + P(4), area.y - P(8), p.w - P(8), area.h + P(16));
    for (int i = 0; i < n; i++) {
      GfxRect r = {area.x, area.y + i * passo - rola + desce, area.w, h};
      float perto = 1 - fabsf(bm.linha - i);
      if (r.y + r.h < area.y || r.y > area.y + area.h) continue;
      if (!ctxAberto) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, area.y, area.y + area.h, ponteiroEvento, NULL, i, 0);
      bcMesEvento(r, agenda_lista(idx[i]), focoCabecalho || perto < 0 ? 0 : perto * bm.painel, 0, a);
    }
    gfx_sem_recorte(); }
}

static void bcMesDesenhar(Uint32 agora) {
  BcMes m = bcMesMedir();
  const char *aviso = avisoFonte();
  bcMesAndar(&m, agora);
  segC1(m.dia.x + m.dia.w, P(136), 1);
  if (aviso) txC1(TXT_ILHA_HORA, 15, aviso, 214, 178, 110, m.cal.x, P(128), 18, m.dia.x + m.dia.w - m.cal.x - P(260), 1);
  bcMesCalendario(&m);
  bcMesDia(&m);
}
