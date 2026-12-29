// Guia TV • paisagem 1920 x 1080. A aba Jogos mantém a largura inteira.
#define BC_SIDE_X     56.0f
#define BC_SIDE_W    286.0f
#define BC_CAT_TOP   150.0f
#define BC_CAT_BOT   970.0f
#define BC_CAT_ROW    61.0f
#define BC_CAT_GAP     8.0f
#define BC_MAIN_X    374.0f
#define BC_MAIN_W   (1490.0f+BC_LARGO+BC_EXTRA)
#define BC_GRID_TOP  150.0f
#define BC_GRID_BOT  970.0f
// Tela mais larga que 16:9 (telefone, ultrawide): entra uma coluna de canais e
// a prévia cresce com o que sobrar. Na TV tudo isto vale zero.
#define BC_SOBRA    fmaxf(0.0f,NV_TELA_W-1920.0f)
#define BC_COLS     (BC_SOBRA>=266.0f?4:3)
#define BC_LARGO    ((BC_COLS-3)*266.0f)
#define BC_EXTRA    floorf(fminf(BC_SOBRA-BC_LARGO,128.0f))
#define BC_CARD_W    250.0f
#define BC_CARD_H    193.0f
#define BC_GAP_X      16.0f
#define BC_GAP_Y      16.0f

#define BC_CAT_TODOS   0
#define BC_CAT_FAV     1
#define BC_CAT_REC     2
#define BC_CAT_JOGOS   3
#define BC_CAT_BASE    4

// A lista de jogos ocupa a largura da grade; a direita fica com a prévia.
#define BC_JOGOS_W (782.0f+BC_LARGO)
#define BC_JOGO_H_FECHADO 152.0f
#define BC_JOGO_H_ABERTO  220.0f
#define BC_JOGO_GAP        14.0f

static int    bcCatSel;      // 0 = Todos, 1 = Favoritos, 2 = Recem assistidos, 3 = Jogos de hoje, 4.. = cats[k]
static int    bcZona = 1;    // 0 = sidebar, 1 = grade/jogos, 2 = botoes topo, 3 = filtro esportes
static int    bcGridFoco;
static int    bcJogoSel;
static int    bcJogoAberto = -1;
static int    bcJogoChipSel = -1;
static BcJogoChip bcChipsCache[BC_JOGO_CANAIS_MAX];
static int        bcChipsCacheN;
static int        bcChipsCacheAbs = -1;
static unsigned   bcChipsCacheGer;
static unsigned   bcChipsCacheCanRev;
static time_t     bcChipsCacheTick;

static int      bcJogosDispIdx[BC_JOGOS_MAX];
static int      bcJogosDispN;
static unsigned bcJogosDispGer;
static unsigned bcJogosDispCanRev;
static time_t   bcJogosDispTick;
static int      bcJogosDispPronto;

static void bcJogosAtualizarDisponiveis(void) {
  time_t tick = time(NULL) / 30;
  if (bcJogosDispPronto && bcJogosDispGer == bcJogosPubGer &&
      bcJogosDispCanRev == canaisRevisao && bcJogosDispTick == tick) {
    return;
  }
  bcJogosDispN = 0;
  for (int i = 0; i < bcJogosPubN && bcJogosDispN < BC_JOGOS_MAX; i++) {
    if (nCanais <= 0 || bcJogoTemCanalDisponivel(&bcJogosPub[i])) {
      bcJogosDispIdx[bcJogosDispN++] = i;
    }
  }
  bcJogosDispGer = bcJogosPubGer;
  bcJogosDispCanRev = canaisRevisao;
  bcJogosDispTick = tick;
  bcJogosDispPronto = 1;
}

static int bcJogoChipsObter(int absIdx, const BcJogoChip **out) {
  time_t tick = time(NULL) / 30;
  if (absIdx < 0 || absIdx >= bcJogosPubN) {
    if (out) *out = NULL;
    return 0;
  }
  if (bcChipsCacheAbs != absIdx || bcChipsCacheGer != bcJogosPubGer ||
      bcChipsCacheCanRev != canaisRevisao || bcChipsCacheTick != tick) {
    bcChipsCacheN = bcJogoMontarChips(&bcJogosPub[absIdx], bcChipsCache, BC_JOGO_CANAIS_MAX);
    bcChipsCacheAbs = absIdx;
    bcChipsCacheGer = bcJogosPubGer;
    bcChipsCacheCanRev = canaisRevisao;
    bcChipsCacheTick = tick;
  }
  if (out) *out = bcChipsCache;
  return bcChipsCacheN;
}
static int    bcSportFiltro = -1; // -1 = Todos, 0..BC_ESPORTE_N-1
static int    bcSportChipFoco = 0;
static int    bcTopoFoco;    // 0 = Buscar, 1 = Atualizar
static float  bcRolCat, bcVelCat;
static float  bcRolGrid, bcVelGrid;
static float  bcRolJogos, bcVelJogos;
static Uint32 bcOkDesde;
static int    bcOkLongo;

static int bcGradeAtiva(void) {
  return aberta && !overlay && !gRetrato();
}

// Programacao real enviada pelo servidor BestCine no campo description
// ("🔴 Agora (12:53–13:45): ..."), ignorando o eco "Canal: <nome>".
static const char *bcDescProgramacao(const GCanal *c) {
  char eco[200];
  if (!c || !c->desc || !c->desc[0]) return NULL;
  snprintf(eco, sizeof eco, "Canal: %s", c->nome ? c->nome : "");
  if (!strcmp(c->desc, eco)) return NULL;
  return c->desc;
}

static int bcLerHora2(const char *p, int *hh, int *mm) {
  if (!p[0] || !p[1] || p[2] != ':' || !p[3] || !p[4]) return 0;
  if (p[0] < '0' || p[0] > '9' || p[1] < '0' || p[1] > '9' ||
      p[3] < '0' || p[3] > '9' || p[4] < '0' || p[4] > '9') return 0;
  *hh = (p[0] - '0') * 10 + (p[1] - '0');
  *mm = (p[3] - '0') * 10 + (p[4] - '0');
  return (*hh >= 0 && *hh <= 23 && *mm >= 0 && *mm <= 59);
}

// Extrai titulo limpo, horarios (HH:MM) e progresso (0.02..1.0) de
// "Agora (HH:MM–HH:MM): Titulo" usando horario de Brasilia (UTC-3).
static int bcExtrairEpgBarra(const char *desc, time_t agoraUtc,
                             char *titDst, size_t titCap,
                             char *iniDst, size_t iniCap,
                             char *fimDst, size_t fimCap,
                             float *progDst) {
  const char *p, *fimLinha;
  int sh = 0, sm = 0, eh = 0, em = 0;
  int iniMin, fimMin, dur, brtMin, dec;
  long long brtSec;
  size_t len;
  float prog;
  if (!desc || !desc[0] || !titDst || !titCap || !iniDst || !iniCap || !fimDst || !fimCap || !progDst)
    return 0;

  fimLinha = desc;
  while (*fimLinha && *fimLinha != '\n' && *fimLinha != '\r') fimLinha++;

  // Procura "agora" (case-insensitive) na primeira linha
  p = desc;
  while (p + 5 <= fimLinha) {
    if ((p[0] == 'a' || p[0] == 'A') &&
        (p[1] == 'g' || p[1] == 'G') &&
        (p[2] == 'o' || p[2] == 'O') &&
        (p[3] == 'r' || p[3] == 'R') &&
        (p[4] == 'a' || p[4] == 'A')) {
      p += 5;
      break;
    }
    p++;
  }
  if (p + 5 > fimLinha) return 0;

  while (p < fimLinha && *p == ' ') p++;
  if (p >= fimLinha || *p != '(') return 0;
  p++;
  while (p < fimLinha && *p == ' ') p++;
  if (p + 5 > fimLinha || !bcLerHora2(p, &sh, &sm)) return 0;
  p += 5;
  while (p < fimLinha && *p == ' ') p++;

  // Separador: '-' ASCII ou en-dash (E2 80 93) / em-dash (E2 80 94)
  if (p < fimLinha && *p == '-') {
    p++;
  } else if (p + 3 <= fimLinha &&
             (unsigned char)p[0] == 0xE2 && (unsigned char)p[1] == 0x80 &&
             ((unsigned char)p[2] == 0x93 || (unsigned char)p[2] == 0x94)) {
    p += 3;
  } else {
    return 0;
  }

  while (p < fimLinha && *p == ' ') p++;
  if (p + 5 > fimLinha || !bcLerHora2(p, &eh, &em)) return 0;
  p += 5;
  while (p < fimLinha && *p == ' ') p++;
  if (p >= fimLinha || *p != ')') return 0;
  p++;
  while (p < fimLinha && *p == ' ') p++;
  if (p >= fimLinha || *p != ':') return 0;
  p++;
  while (p < fimLinha && *p == ' ') p++;
  if (p >= fimLinha) return 0;

  len = (size_t)(fimLinha - p);
  while (len > 0 && (p[len - 1] == ' ' || p[len - 1] == '\t')) len--;
  if (!len) return 0;
  if (len >= titCap) len = titCap - 1;
  memcpy(titDst, p, len);
  titDst[len] = 0;

  iniMin = sh * 60 + sm;
  fimMin = eh * 60 + em;
  dur = (fimMin > iniMin) ? (fimMin - iniMin) : ((1440 - iniMin) + fimMin);
  if (dur <= 0 || dur > 12 * 60) return 0;

  brtSec = (long long)agoraUtc - 3LL * 3600LL;
  brtMin = (int)(((brtSec / 60LL) % 1440LL + 1440LL) % 1440LL);
  dec = (fimMin > iniMin)
        ? (brtMin - iniMin)
        : (brtMin >= iniMin ? (brtMin - iniMin) : ((1440 - iniMin) + brtMin));
  prog = (float)dec / (float)dur;
  if (prog < 0.02f) prog = 0.02f;
  if (prog > 1.0f) prog = 1.0f;

  snprintf(iniDst, iniCap, "%02d:%02d", sh, sm);
  snprintf(fimDst, fimCap, "%02d:%02d", eh, em);
  *progDst = prog;
  return 1;
}

static int      *bcCatOrd = NULL;
static int       bcCatOrdCap = 0;
static int      *bcTodosOrd = NULL;
static int      *bcCatCanOrd = NULL;
static int       bcCanOrdCap = 0;
static unsigned  bcOrdRev = 0xFFFFFFFFu;
static int       bcOrdCatsN = -1;
static int       bcOrdCanaisN = -1;

static int bcCmpStrIcase(const char *a, const char *b) {
  if (!a) a = "";
  if (!b) b = "";
  while (*a && *b) {
    unsigned char ca = (unsigned char)*a++;
    unsigned char cb = (unsigned char)*b++;
    if (ca >= 'A' && ca <= 'Z') ca = (unsigned char)(ca - 'A' + 'a');
    if (cb >= 'A' && cb <= 'Z') cb = (unsigned char)(cb - 'A' + 'a');
    if (ca != cb) return (int)ca - (int)cb;
  }
  return (int)(unsigned char)*a - (int)(unsigned char)*b;
}

static int bcCmpCatIdx(const void *pa, const void *pb) {
  int ia = *(const int *)pa;
  int ib = *(const int *)pb;
  int r = bcCmpStrIcase(cats[ia].nome, cats[ib].nome);
  return r != 0 ? r : (ia - ib);
}

static int bcCmpCanalIdx(const void *pa, const void *pb) {
  int ia = *(const int *)pa;
  int ib = *(const int *)pb;
  int r = bcCmpStrIcase(canais[ia].nome, canais[ib].nome);
  return r != 0 ? r : (ia - ib);
}

// FAVORITOS PRIMEIRO EM TODOS (Ajustes › TV ao vivo › "Favoritos primeiro em
// Todos"): os favoritos no topo, cada grupo em ordem alfabetica. A ordem de
// Todos depende entao dos favoritos: a assinatura deles entra na chave do cache.
static int bcCmpTodosFavIdx(const void *pa, const void *pb) {
  int ia = *(const int *)pa;
  int ib = *(const int *)pb;
  int fa = canais[ia].fav != 0, fb = canais[ib].fav != 0;
  if (fa != fb) return fb - fa;
  return bcCmpCanalIdx(pa, pb);
}
static unsigned bcOrdFavSig = 0xFFFFFFFFu;
static unsigned bcFavAssinatura(void) {
  unsigned h = 2166136261u;
  if (!ajustes_ltv_fav_todos()) return 0;
  // favOrd e refeito a cada troca de favorito; percorrer ele (e nao canais[])
  // mantem o custo no tamanho da lista de favoritos, chamado a cada cartao.
  for (int i = 0; i < nFavOrd; i++) h = (h ^ (unsigned)favOrd[i]) * 16777619u;
  h = (h ^ (unsigned)nFavOrd) * 16777619u;
  return h | 1u;   // nunca 0: 0 e "desligado"
}

static void bcGarantirOrdenacao(void) {
  unsigned favSig = bcFavAssinatura();
  if (bcOrdRev == canaisRevisao && bcOrdCatsN == nCats && bcOrdCanaisN == nCanais && bcOrdFavSig == favSig) return;
  bcOrdRev = canaisRevisao;
  bcOrdCatsN = nCats;
  bcOrdCanaisN = nCanais;
  bcOrdFavSig = favSig;

  if (nCats > 0) {
    if (nCats > bcCatOrdCap) {
      int *p = (int *)realloc(bcCatOrd, sizeof(int) * (size_t)nCats);
      if (p) { bcCatOrd = p; bcCatOrdCap = nCats; }
    }
    if (bcCatOrd && bcCatOrdCap >= nCats) {
      for (int i = 0; i < nCats; i++) bcCatOrd[i] = i;
      qsort(bcCatOrd, (size_t)nCats, sizeof(int), bcCmpCatIdx);
    }
  }

  if (nCanais > 0) {
    if (nCanais > bcCanOrdCap) {
      int *p1 = (int *)realloc(bcTodosOrd, sizeof(int) * (size_t)nCanais);
      int *p2 = (int *)realloc(bcCatCanOrd, sizeof(int) * (size_t)nCanais);
      if (p1) bcTodosOrd = p1;
      if (p2) bcCatCanOrd = p2;
      if (p1 && p2) bcCanOrdCap = nCanais;
    }
    if (bcTodosOrd && bcCanOrdCap >= nCanais) {
      for (int i = 0; i < nCanais; i++) bcTodosOrd[i] = i;
      qsort(bcTodosOrd, (size_t)nCanais, sizeof(int), favSig ? bcCmpTodosFavIdx : bcCmpCanalIdx);
    }
    if (bcCatCanOrd && bcCanOrdCap >= nCanais) {
      for (int i = 0; i < nCanais; i++) bcCatCanOrd[i] = i;
      for (int k = 0; k < nCats; k++) {
        int ini = catIni[k];
        int cnt = catN[k];
        if (ini >= 0 && cnt > 1 && ini + cnt <= nCanais) {
          qsort(bcCatCanOrd + ini, (size_t)cnt, sizeof(int), bcCmpCanalIdx);
        }
      }
    }
  }
}

static int bcCatIndiceReal(int uiCatIdx) {
  int pos = uiCatIdx - BC_CAT_BASE;
  if (pos < 0 || pos >= nCats) return -1;
  bcGarantirOrdenacao();
  if (bcCatOrd && bcCatOrdCap >= nCats) return bcCatOrd[pos];
  return pos;
}

static int bcTotalCats(void) { return BC_CAT_BASE + nCats; }

// ORDEM DAS CATEGORIAS FIXAS (Ajustes › TV ao vivo › "Ordem das categorias da
// TV ao vivo"): bcCatSel continua sendo o indice BC_CAT_* (o resto do guia nao
// muda); so a POSICAO na barra das quatro primeiras segue a ordem do perfil.
_Static_assert(BC_CAT_BASE == AJUSTES_LTV_FIXAS, "ordem da TV ao vivo cobre as categorias fixas");
static int bcCatNaPos(int pos) {
  int o[AJUSTES_LTV_FIXAS];
  if (pos < 0 || pos >= BC_CAT_BASE) return pos;
  ajustes_ltv_ordem(o);
  return o[pos];
}
static int bcPosDaCat(int cat) {
  int o[AJUSTES_LTV_FIXAS], p;
  if (cat < 0 || cat >= BC_CAT_BASE) return cat;
  ajustes_ltv_ordem(o);
  for (p = 0; p < BC_CAT_BASE; p++) if (o[p] == cat) return p;
  return cat;
}

static int bcCatContagem(int idx) {
  if (idx == BC_CAT_TODOS) return nCanais;
  if (idx == BC_CAT_FAV) return nFavOrd;
  if (idx == BC_CAT_REC) return nRecOrd;
  if (idx == BC_CAT_JOGOS) {
    bcJogosAtualizarDisponiveis();
    return bcJogosDispN;
  }
  {
    int realK = bcCatIndiceReal(idx);
    if (realK >= 0) return catN[realK];
  }
  return 0;
}

static const char *bcCatNome(int idx) {
  if (idx == BC_CAT_TODOS) return i18n("Todos");
  if (idx == BC_CAT_FAV) return "\xe2\x98\x85 Favoritos";
  if (idx == BC_CAT_REC) return i18n("Recém assistidos");
  if (idx == BC_CAT_JOGOS) return "Jogos de hoje";
  {
    int realK = bcCatIndiceReal(idx);
    if (realK >= 0) return cats[realK].nome;
  }
  return "";
}

static int bcListaN(void) {
  if (bcCatSel == BC_CAT_JOGOS) return 0;
  return bcCatContagem(bcCatSel);
}

static GCanal *bcListaCanal(int idx) {
  if (idx < 0 || bcCatSel == BC_CAT_JOGOS) return NULL;
  if (bcCatSel == BC_CAT_TODOS) {
    if (idx >= nCanais) return NULL;
    bcGarantirOrdenacao();
    if (bcTodosOrd && bcCanOrdCap >= nCanais) return &canais[bcTodosOrd[idx]];
    return &canais[idx];
  }
  if (bcCatSel == BC_CAT_FAV) return idx < nFavOrd ? &canais[favOrd[idx]] : NULL;
  if (bcCatSel == BC_CAT_REC) return idx < nRecOrd ? &canais[recOrd[idx]] : NULL;
  {
    int realK = bcCatIndiceReal(bcCatSel);
    if (realK >= 0 && idx < catN[realK]) {
      int pos = catIni[realK] + idx;
      if (bcCatCanOrd && bcCanOrdCap >= nCanais && pos >= 0 && pos < nCanais) {
        return &canais[bcCatCanOrd[pos]];
      }
      return &canais[pos];
    }
  }
  return NULL;
}

static int bcJogosSportChips(int *outEsportes, int *outCounts) {
  int counts[BC_ESPORTE_MAX];
  int espN = bcEsportePubN();
  int w = 0;
  if (!bcJogosPubPronto && bcJogosPubN == 0) return 0;
  bcJogosAtualizarDisponiveis();
  if (espN > BC_ESPORTE_MAX) espN = BC_ESPORTE_MAX;
  for (int e = 0; e < espN; e++) counts[e] = 0;
  for (int i = 0; i < bcJogosDispN; i++) {
    int e = bcJogosPub[bcJogosDispIdx[i]].esporte;
    if (e >= 0 && e < espN) counts[e]++;
  }
  if (outEsportes) outEsportes[w] = -1;
  if (outCounts) outCounts[w] = bcJogosDispN;
  w++;
  for (int e = 0; e < espN; e++) {
    if (outEsportes) outEsportes[w] = e;
    if (outCounts) outCounts[w] = counts[e];
    w++;
  }
  return w;
}

static int bcJogosVisiveisN(void) {
  bcJogosAtualizarDisponiveis();
  if (bcSportFiltro < 0) return bcJogosDispN;
  int c = 0;
  for (int i = 0; i < bcJogosDispN; i++) {
    if (bcJogosPub[bcJogosDispIdx[i]].esporte == bcSportFiltro) c++;
  }
  return c;
}

static int bcJogosVisivelIdx(int visIdx) {
  bcJogosAtualizarDisponiveis();
  if (visIdx < 0) return -1;
  if (bcSportFiltro < 0) return visIdx < bcJogosDispN ? bcJogosDispIdx[visIdx] : -1;
  int seen = 0;
  for (int i = 0; i < bcJogosDispN; i++) {
    int absI = bcJogosDispIdx[i];
    if (bcJogosPub[absI].esporte == bcSportFiltro) {
      if (seen == visIdx) return absI;
      seen++;
    }
  }
  return -1;
}

static void bcAjustarFoco(void) {
  int tot = bcTotalCats(), n;
  if (bcCatSel >= tot) bcCatSel = 0;
  if (bcCatSel < 0) bcCatSel = 0;
  if (bcCatSel == BC_CAT_JOGOS) {
    int chipsN = bcJogosSportChips(NULL, NULL);
    if (bcSportFiltro >= bcEsportePubN()) bcSportFiltro = -1;
    if (chipsN <= 0) {
      bcSportChipFoco = 0;
      if (bcZona == 3) bcZona = 1;
    } else if (bcSportChipFoco >= chipsN) {
      bcSportChipFoco = chipsN - 1;
    }
    int vn = bcJogosVisiveisN();
    if (vn <= 0) {
      bcJogoSel = 0;
      bcJogoAberto = -1;
      bcJogoChipSel = -1;
    } else {
      if (bcJogoSel >= vn) bcJogoSel = vn - 1;
      if (bcJogoSel < 0) bcJogoSel = 0;
      if (bcJogoAberto >= vn) bcJogoAberto = -1;
      if (bcJogoAberto != bcJogoSel) bcJogoChipSel = -1;
      else if (bcJogoAberto >= 0) {
        int absIdx = bcJogosVisivelIdx(bcJogoAberto);
        int nc = absIdx >= 0 ? bcJogoChipsObter(absIdx, NULL) : 0;
        if (nc <= 0) bcJogoChipSel = -1;
        else if (bcJogoChipSel >= nc) bcJogoChipSel = nc - 1;
      }
    }
    return;
  }
  if (bcZona == 3) bcZona = 1;
  n = bcListaN();
  if (n <= 0) bcGridFoco = 0;
  else if (bcGridFoco >= n) bcGridFoco = n - 1;
  if (bcGridFoco < 0) bcGridFoco = 0;
}

static void bcSelecionarCat(int idx) {
  int tot = bcTotalCats();
  if (idx < 0) idx = 0;
  if (idx >= tot) idx = tot - 1;
  if (bcCatSel != idx) {
    bcCatSel = idx;
    bcGridFoco = 0;
    bcRolGrid = 0.0f;
    bcVelGrid = 0.0f;
    bcJogoSel = 0;
    bcJogoAberto = -1;
    bcJogoChipSel = -1;
    bcRolJogos = 0.0f;
    bcVelJogos = 0.0f;
    if (idx == BC_CAT_JOGOS) bcJogosIniciar(0);
  }
}
// Seleciona pela POSICAO na barra (setas, ponteiro), ja na ordem do perfil.
static void bcSelecionarPos(int pos) {
  int tot = bcTotalCats();
  if (pos >= tot) pos = tot - 1;
  if (pos < 0) pos = 0;
  bcSelecionarCat(bcCatNaPos(pos));
}
// AO ABRIR A TV AO VIVO: a categoria que o perfil pos em primeiro. So quando a
// primeira muda (primeira abertura, ou a pessoa trocou nos Ajustes): no resto
// do tempo a ultima categoria escolhida continua, como sempre foi.
static int bcPrimeiraAplicada = -1;
static void bcGradeEntrar(void) {
  int primeira = bcCatNaPos(0);
  if (primeira == bcPrimeiraAplicada) return;
  bcPrimeiraAplicada = primeira;
  bcSelecionarCat(primeira);
}

static void bcAlternarFavoritoAtual(void) {
  GCanal *c = bcListaCanal(bcGridFoco);
  if (!c) return;
  favAlternar(c);
  bcFocarId(c->id, 0);
  glem_aviso_curto(c->fav ? "\xe2\x98\x85 Adicionado aos Favoritos" : "Removido dos Favoritos");
  bcAjustarFoco();
}

static int bcAreaDireitaTemItens(void) {
  return bcCatSel == BC_CAT_JOGOS ? (bcJogosVisiveisN() > 0) : (bcListaN() > 0);
}

// O canal da prévia: o chip em foco, ou o primeiro que existe na lista.
static GCanal *bcJogoCanal(void) {
  const BcJogoChip *chips = NULL;
  int absIdx = bcJogosVisivelIdx(bcJogoSel);
  int nc = absIdx >= 0 ? bcJogoChipsObter(absIdx, &chips) : 0;
  if (!chips) return NULL;
  if (bcJogoAberto == bcJogoSel && bcJogoChipSel >= 0 && bcJogoChipSel < nc)
    return chips[bcJogoChipSel].canal;
  for (int i = 0; i < nc; i++) if (chips[i].canal) return chips[i].canal;
  return NULL;
}

static void bcJogoAbrirChip(int visIdx, int chipIdx) {
  const BcJogoChip *chips = NULL;
  int absIdx = bcJogosVisivelIdx(visIdx);
  int nc = absIdx >= 0 ? bcJogoChipsObter(absIdx, &chips) : 0;
  if (!chips || chipIdx < 0 || chipIdx >= nc) return;
  if (chips[chipIdx].canal) {
    guia_focar_id(chips[chipIdx].canal->id);
    pedirCanal(chips[chipIdx].canal);
    return;
  }
  bcJogoTermoBusca(chips[chipIdx].rotulo, buscaTexto, sizeof buscaTexto);
  buscaAbrir();
}

static void bcPonteiroSportFocar(int i, int b) {
  (void)b;
  int esp[BC_ESPORTE_MAX + 1];
  int cn = bcJogosSportChips(esp, NULL);
  if (i >= 0 && i < cn) {
    bcZona = 3;
    bcSportChipFoco = i;
  }
}
static void bcPonteiroSportAtivar(int i, int b) {
  (void)b;
  int esp[BC_ESPORTE_MAX + 1];
  int cn = bcJogosSportChips(esp, NULL);
  if (i >= 0 && i < cn) {
    bcZona = 3;
    bcSportChipFoco = i;
    bcSportFiltro = (bcSportFiltro == esp[i] && esp[i] >= 0) ? -1 : esp[i];
    bcJogoSel = 0; bcJogoAberto = -1; bcJogoChipSel = -1; bcRolJogos = 0.0f; bcVelJogos = 0.0f;
  }
}

static void bcPonteiroCatFocar(int i, int b) {
  (void)b;
  bcSelecionarPos(i);
  bcZona = 0;
}
static void bcPonteiroCatAtivar(int i, int b) {
  (void)b;
  bcSelecionarPos(i);
  bcZona = bcAreaDireitaTemItens() ? 1 : 0;
}

static void bcPonteiroTopoFocar(int i, int b) {
  (void)b;
  bcZona = 2;
  bcTopoFoco = i ? 1 : 0;
}
static void bcPonteiroTopoAtivar(int i, int b) {
  (void)b;
  bcZona = 2;
  bcTopoFoco = i ? 1 : 0;
  if (bcTopoFoco == 0) buscaAbrir();
  else if (bcCatSel == BC_CAT_JOGOS) {
    bcJogosIniciar(1);
    glem_aviso_curto("Atualizando jogos de hoje…");
  } else {
    guia_recarregar(0);
    glem_aviso_curto("Atualizando canais BestCine…");
  }
}

static void bcPonteiroJogoFocar(int i, int b) {
  (void)b;
  if (i < 0 || i >= bcJogosVisiveisN()) return;
  bcZona = 1;
  bcJogoSel = i;
  if (bcJogoAberto != i) bcJogoChipSel = -1;
}

static void bcPonteiroJogoAtivar(int i, int b) {
  (void)b;
  if (i < 0 || i >= bcJogosVisiveisN()) return;
  bcZona = 1;
  bcJogoSel = i;
  if (bcJogoAberto == i) {
    bcJogoAberto = -1;
    bcJogoChipSel = -1;
  } else {
    int absIdx = bcJogosVisivelIdx(i);
    bcJogoAberto = i;
    bcJogoChipSel = (absIdx >= 0 && bcJogoChipsObter(absIdx, NULL) > 0) ? 0 : -1;
  }
}

static void bcPonteiroJogoChipFocar(int packed, int b) {
  int j = packed / 32, c = packed % 32;
  int absIdx = bcJogosVisivelIdx(j);
  int nc = absIdx >= 0 ? bcJogoChipsObter(absIdx, NULL) : 0;
  (void)b;
  if (absIdx < 0 || c < 0 || c >= nc) return;
  bcZona = 1;
  bcJogoSel = j;
  bcJogoAberto = j;
  bcJogoChipSel = c;
}

static void bcPonteiroJogoChipAtivar(int packed, int b) {
  int j = packed / 32, c = packed % 32;
  (void)b;
  bcPonteiroJogoChipFocar(packed, b);
  bcJogoAbrirChip(j, c);
}

static void bcPonteiroCardFocar(int i, int b) {
  int n = bcListaN();
  (void)b;
  if (i < 0 || i >= n) return;
  bcZona = 1;
  bcGridFoco = i;
}
static void bcPonteiroCardAtivar(int i, int b) {
  int n = bcListaN();
  GCanal *c;
  (void)b;
  if (i < 0 || i >= n) return;
  bcZona = 1;
  bcGridFoco = i;
  c = bcListaCanal(i);
  if (c) {
    if (ponteiro_ok_longo()) bcAlternarFavoritoAtual();
    else pedirCanal(c);
  }
}

#include "guia_tv_foco.inc"

static void bcGradeAbrir(void) {
  bcAguardarLista = !nCanais && bcCatSel != BC_CAT_JOGOS;
  bcAlvo[0] = 0;
  bcTentou = 0;
  bcOkDesde = 0;
  bcOkLongo = 0;
  bcJogosIniciar(0);
  bcJogosSincronizar();
  bcAjustarFoco();
  bcZona = bcAreaDireitaTemItens() ? 1 : 0;
}

static float bcJogosYDe(int visIdx) {
  float y = 0.0f;
  int vn = bcJogosVisiveisN();
  for (int i = 0; i < visIdx && i < vn; i++) {
    y += (i == bcJogoAberto ? BC_JOGO_H_ABERTO : BC_JOGO_H_FECHADO) + BC_JOGO_GAP;
  }
  return y;
}

static void bcGradeAtualizar(float dt, Uint32 agora) {
  int tot = bcTotalCats();
  int n = bcListaN();
  bcJogosSincronizar();
  bcAjustarFoco();

  if (bcOkDesde && !bcOkLongo && segurar_venceu(agora, bcOkDesde, "guia-bc")) {
    bcOkLongo = 1;
    if (bcZona == 1 && bcCatSel != BC_CAT_JOGOS) bcAlternarFavoritoAtual();
  }

  bcSeguirFoco(agora);

  // Rolagem suave da sidebar de categorias
  {
    float areaH = BC_CAT_BOT - BC_CAT_TOP;
    float passo = BC_CAT_ROW + BC_CAT_GAP;
    float totalH = (float)tot * passo;
    float alvo = (float)bcPosDaCat(bcCatSel) * passo - areaH * 0.42f + BC_CAT_ROW * 0.5f;
    float maxR = totalH - areaH;
    if (maxR < 0.0f) maxR = 0.0f;
    if (alvo < 0.0f) alvo = 0.0f;
    if (alvo > maxR) alvo = maxR;
    bcRolCat = anim_mola2(&bcVelCat, bcRolCat, alvo, dt, NV_MOLA_SCROLL);
  }

  // Rolagem suave dos Jogos de hoje
  if (bcCatSel == BC_CAT_JOGOS) {
    int vn = bcJogosVisiveisN();
    float barH = bcJogosSportChips(NULL, NULL) > 0 ? 54.0f : 0.0f;
    float areaH = BC_GRID_BOT - (BC_GRID_TOP + barH);
    float totalH = bcJogosYDe(vn) + 40.0f;
    float selH = (bcJogoSel == bcJogoAberto) ? BC_JOGO_H_ABERTO : BC_JOGO_H_FECHADO;
    float alvo = bcJogosYDe(bcJogoSel) - areaH * 0.35f + selH * 0.5f;
    float maxR = totalH - areaH;
    if (maxR < 0.0f) maxR = 0.0f;
    if (alvo < 0.0f) alvo = 0.0f;
    if (alvo > maxR) alvo = maxR;
    bcRolJogos = anim_mola2(&bcVelJogos, bcRolJogos, alvo, dt, NV_MOLA_SCROLL);
    return;
  }

  // Quatro linhas completas. Movimentos longos nunca deixam o seletor fora da tela.
  {
    int linhas = (n + BC_COLS - 1) / BC_COLS;
    int lin = bcGridFoco / BC_COLS;
    float areaH = BC_GRID_BOT - BC_GRID_TOP;
    float passo = BC_CARD_H + BC_GAP_Y;
    float totalH = (float)linhas * passo;
    float alvo = (float)(lin - 1) * passo;
    float maxR = totalH - areaH - BC_GAP_Y;
    if (maxR < 0.0f) maxR = 0.0f;
    if (alvo < 0.0f) alvo = 0.0f;
    if (alvo > maxR) alvo = maxR;
    if (fabsf(bcRolGrid - alvo) > 2.0f * passo) { bcRolGrid = alvo; bcVelGrid = 0; }
    bcRolGrid = anim_mola2(&bcVelGrid, bcRolGrid, alvo, dt, NV_MOLA_SCROLL);
  }
}

static int bcGradeEvento(const SDL_Event *e) {
  if (!bcGradeAtiva()) return 0;
  if (e->type == SDL_KEYUP) {
    SDL_Keycode k = e->key.keysym.sym;
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (bcOkDesde && !bcOkLongo) {
        if (bcZona == 1) {
          if (bcCatSel == BC_CAT_JOGOS) {
            int vn = bcJogosVisiveisN();
            if (bcJogoSel >= 0 && bcJogoSel < vn) {
              if (bcJogoAberto == bcJogoSel && bcJogoChipSel >= 0) {
                bcJogoAbrirChip(bcJogoSel, bcJogoChipSel);
              } else if (bcJogoAberto == bcJogoSel) {
                bcJogoAberto = -1;
                bcJogoChipSel = -1;
              } else {
                int absIdx = bcJogosVisivelIdx(bcJogoSel);
                bcJogoAberto = bcJogoSel;
                bcJogoChipSel = (absIdx >= 0 && bcJogoChipsObter(absIdx, NULL) > 0) ? 0 : -1;
              }
            }
          } else {
            GCanal *c = bcListaCanal(bcGridFoco);
            if (c) pedirCanal(c);
          }
        } else if (bcZona == 3) {
          bcPonteiroSportAtivar(bcSportChipFoco, 1);
        } else if (bcZona == 0) {
          if (bcAreaDireitaTemItens()) bcZona = 1;
        } else if (bcZona == 2) {
          if (bcTopoFoco == 0) buscaAbrir();
          else if (bcCatSel == BC_CAT_JOGOS) {
            bcJogosIniciar(1);
            glem_aviso_curto("Atualizando jogos de hoje…");
          } else {
            guia_recarregar(0);
            glem_aviso_curto("Atualizando canais BestCine…");
          }
        }
      }
      bcOkDesde = 0;
      bcOkLongo = 0;
    }
    return 1;
  }
  if (e->type != SDL_KEYDOWN) return 1;
  bcAguardarLista = 0;

  SDL_Keycode k = e->key.keysym.sym;
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
      k == SDLK_DELETE || e->key.keysym.scancode == NV_SCANCODE_BACK) {
    bcOkDesde = 0; bcOkLongo = 0;
    if (bcCatSel == BC_CAT_JOGOS && bcZona == 1 && bcJogoAberto >= 0) {
      bcJogoAberto = -1;
      bcJogoChipSel = -1;
      return 1;
    }
    sair();
    return 1;
  }

  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (!e->key.repeat) {
      bcOkDesde = SDL_GetTicks();
      if (!bcOkDesde) bcOkDesde = 1;
      bcOkLongo = 0;
    }
    return 1;
  }

  bcAjustarFoco();
  if (bcZona == 0) {
    int tot = bcTotalCats();
    int pos = bcPosDaCat(bcCatSel);
    if (k == SDLK_UP && pos == 0) { bcZona = 2; bcTopoFoco = 0; }
    else if (k == SDLK_UP && pos > 0) bcSelecionarPos(pos - 1);
    else if (k == SDLK_DOWN && pos + 1 < tot) bcSelecionarPos(pos + 1);
    else if (k == SDLK_PAGEUP) bcSelecionarPos(pos - 8);
    else if (k == SDLK_PAGEDOWN) bcSelecionarPos(pos + 8);
    else if (k == SDLK_RIGHT) {
      if (bcAreaDireitaTemItens()) bcZona = 1;
      else if (bcCatSel == BC_CAT_JOGOS && bcJogosSportChips(NULL, NULL) > 0) bcZona = 3;
      else { bcZona = 2; bcTopoFoco = 0; }
    }
    return 1;
  }

  if (bcZona == 2) {
    if (k == SDLK_LEFT) {
      if (bcTopoFoco > 0) bcTopoFoco--;
      else bcZona = 0;
    } else if (k == SDLK_RIGHT) {
      if (bcTopoFoco < 1) bcTopoFoco++;
    } else if (k == SDLK_DOWN) {
      if (bcCatSel == BC_CAT_JOGOS && bcJogosSportChips(NULL, NULL) > 0) {
        bcZona = 3;
      } else if (bcAreaDireitaTemItens()) {
        bcZona = 1;
      } else {
        bcZona = 0;
      }
    }
    return 1;
  }

  if (bcZona == 3) {
    int chipsN = bcJogosSportChips(NULL, NULL);
    if (chipsN <= 0 || bcCatSel != BC_CAT_JOGOS) { bcZona = 1; return 1; }
    if (k == SDLK_LEFT) {
      if (bcSportChipFoco > 0) bcSportChipFoco--;
      else bcZona = 0;
    } else if (k == SDLK_RIGHT) {
      if (bcSportChipFoco + 1 < chipsN) bcSportChipFoco++;
    } else if (k == SDLK_UP) {
      bcZona = 2;
      bcTopoFoco = 0;
    } else if (k == SDLK_DOWN) {
      if (bcAreaDireitaTemItens()) bcZona = 1;
    }
    return 1;
  }

  if (bcCatSel == BC_CAT_JOGOS) {
    int vn = bcJogosVisiveisN();
    if (vn <= 0) { bcZona = 0; return 1; }
    int absSel = bcJogosVisivelIdx(bcJogoSel);
    int ncSel = absSel >= 0 ? bcJogoChipsObter(absSel, NULL) : 0;
    if (k == SDLK_LEFT) {
      if (bcJogoAberto == bcJogoSel && bcJogoChipSel > 0) bcJogoChipSel--;
      else bcZona = 0;
    } else if (k == SDLK_RIGHT) {
      if (bcJogoAberto == bcJogoSel && ncSel > 0) {
        if (bcJogoChipSel < 0) bcJogoChipSel = 0;
        else if (bcJogoChipSel + 1 < ncSel) bcJogoChipSel++;
      }
    } else if (k == SDLK_UP) {
      if (bcJogoAberto == bcJogoSel && bcJogoChipSel >= 0) {
        bcJogoChipSel = -1;
      } else if (bcJogoSel > 0) {
        bcJogoSel--;
        bcJogoChipSel = -1;
      } else if (bcJogosSportChips(NULL, NULL) > 0) {
        bcZona = 3;
      } else {
        bcZona = 2;
        bcTopoFoco = 0;
      }
    } else if (k == SDLK_DOWN) {
      if (bcJogoAberto == bcJogoSel && ncSel > 0 && bcJogoChipSel < 0) {
        bcJogoChipSel = 0;
      } else if (bcJogoSel + 1 < vn) {
        bcJogoSel++;
        bcJogoChipSel = -1;
      }
    } else if (k == SDLK_PAGEUP) {
      bcJogoSel -= 5;
      if (bcJogoSel < 0) bcJogoSel = 0;
      bcJogoChipSel = -1;
    } else if (k == SDLK_PAGEDOWN) {
      bcJogoSel += 5;
      if (bcJogoSel >= vn) bcJogoSel = vn - 1;
      bcJogoChipSel = -1;
    }
    return 1;
  }

  // bcZona == 1 (grade de canais em 3 colunas)
  {
    int n = bcListaN();
    if (n <= 0) { bcZona = 0; return 1; }
    int col = bcGridFoco % BC_COLS;
    if (k == SDLK_LEFT) {
      if (col > 0) bcGridFoco--;
      else bcZona = 0;
    } else if (k == SDLK_RIGHT) {
      if (bcGridFoco + 1 < n && col + 1 < BC_COLS) bcGridFoco++;
    } else if (k == SDLK_UP) {
      if (bcGridFoco >= BC_COLS) bcGridFoco -= BC_COLS;
      else { bcZona = 2; bcTopoFoco = col == BC_COLS - 1; }
    } else if (k == SDLK_DOWN) {
      if (bcGridFoco + BC_COLS < n) bcGridFoco += BC_COLS;
      else if (bcGridFoco / BC_COLS < (n - 1) / BC_COLS) bcGridFoco = n - 1;
    } else if (k == SDLK_PAGEUP) {
      bcGridFoco -= BC_COLS * 3;
      if (bcGridFoco < 0) bcGridFoco = 0;
    } else if (k == SDLK_PAGEDOWN) {
      bcGridFoco += BC_COLS * 3;
      if (bcGridFoco >= n) bcGridFoco = n - 1;
    }
  }
  return 1;
}

#include "guia_vidro.inc"

// Quanto uma fila horizontal anda para o item que termina em `fim` caber.
static float bcFilaDesloc(float total, float fim, float larg) {
  float max = fmaxf(0.0f, total - larg);
  return anim_clamp(fim - larg + 60.0f, 0.0f, max);
}
static void bcJogoChipTexto(const BcJogoChip *ch, char *dst, size_t n) {
          if (ch->confirmadoEpg) {
            snprintf(dst, n, "\xe2\x9c\x93 \xe2\x96\xb6 %s", ch->rotulo);
          } else if (ch->conflitoEpg && ch->epgNota[0]) {
            snprintf(dst, n, "! %s (EPG: %.22s)", ch->rotulo, ch->epgNota);
          } else {
            snprintf(dst, n, "%s %s", ch->canal ? "\xe2\x96\xb6" : "\xe2\x80\xa2", ch->rotulo);
          }
}

static void bcDesenharJogos(float a) {
  int sportEsp[BC_ESPORTE_MAX + 1], sportCnt[BC_ESPORTE_MAX + 1];
  int chipsN = bcJogosSportChips(sportEsp, sportCnt);
  float listTop = BC_GRID_TOP + (chipsN > 0 ? 54.0f : 0.0f);
  int vn = bcJogosVisiveisN();

  if (chipsN > 0) {
    float cx = BC_MAIN_X, fim = 0.0f, total = 0.0f;
    int alvo = 0;
    for (int ci = 0; ci < chipsN; ci++) if (sportEsp[ci] == bcSportFiltro) alvo = ci;
    if (bcZona == 3) alvo = bcSportChipFoco;
    for (int ci = 0; ci < chipsN; ci++) {
      char rot[64];
      if (sportEsp[ci] < 0) snprintf(rot, sizeof rot, "Todos (%d)", sportCnt[ci]);
      else snprintf(rot, sizeof rot, "%s (%d)", bcEsporteNome(sportEsp[ci]), sportCnt[ci]);
      total += (float)txt_linha_corta(TXT_CAPTION, rot, 200, 211, 228, 255, 220.0f).w + 38.0f;
      if (ci == alvo) fim = total;
    }
    cx -= bcFilaDesloc(total - 10.0f, fim, BC_JOGOS_W);
    gfx_recorte(BC_MAIN_X - 6.0f, BC_GRID_TOP - 6.0f, BC_JOGOS_W + 12.0f, 52.0f);
    for (int ci = 0; ci < chipsN; ci++) {
      char rot[64];
      TxtLinha cl;
      float cw;
      GfxRect chip;
      int ativo = (sportEsp[ci] == bcSportFiltro);
      int foc = (bcZona == 3 && bcSportChipFoco == ci);
      if (sportEsp[ci] < 0) snprintf(rot, sizeof rot, "Todos (%d)", sportCnt[ci]);
      else snprintf(rot, sizeof rot, "%s (%d)", bcEsporteNome(sportEsp[ci]), sportCnt[ci]);
      cl = txt_linha_corta(TXT_CAPTION, rot,
                           foc ? 18 : ativo ? 245 : 200, foc ? 19 : ativo ? 247 : 211, foc ? 22 : ativo ? 252 : 228, 255, 220.0f);
      cw = (float)cl.w + 28.0f;
      if (cx + cw < BC_MAIN_X || cx > BC_MAIN_X + BC_JOGOS_W) { cx += cw + 10.0f; continue; }
      chip = (GfxRect){ cx, BC_GRID_TOP, cw, 40.0f };
      if (a > 0.99f) {
        ponteiro_alvo_faixa(chip.x, chip.y, chip.w, chip.h, BC_GRID_TOP - 4.0f, BC_GRID_TOP + 46.0f,
                            bcPonteiroSportFocar, bcPonteiroSportAtivar, ci, 0);
      }
      if (foc) tvBloco(chip, 20.0f, TV_GELO, a);
      else tvVidro(chip, 20.0f, ativo ? 0.85f : 0.45f, TV_AZUL, a);
      if (ativo && !foc) tvBloco(chip, 20.0f, TV_BRANCO, 0.12f * a);
      txt_desenhar_alpha(cl, chip.x + 14.0f, chip.y + (chip.h - (float)cl.h) * 0.5f, a);
      cx += cw + 10.0f;
    }
    gfx_sem_recorte();
  }

  gfx_recorte(BC_MAIN_X - 8.0f, listTop - 8.0f, BC_JOGOS_W + 16.0f, BC_GRID_BOT - listTop + 16.0f);
  if (bcJogosPubCarregando && bcJogosPubN == 0) {
    TxtLinha l = txt_linha_corta(TXT_CAPTION, "Carregando jogos de hoje…", 160, 174, 192, 255, BC_JOGOS_W - 24.0f);
    txt_desenhar_alpha(l, BC_MAIN_X + (BC_JOGOS_W - (float)l.w) * 0.5f, listTop + 200.0f, a);
    gfx_sem_recorte();
    return;
  }
  if (bcJogosPubFalhou && bcJogosPubN == 0) {
    TxtLinha l = txt_linha_corta(TXT_CAPTION, "Não foi possível carregar os jogos de hoje. Pressione Atualizar.", 160, 174, 192, 255, BC_JOGOS_W - 24.0f);
    txt_desenhar_alpha(l, BC_MAIN_X + (BC_JOGOS_W - (float)l.w) * 0.5f, listTop + 200.0f, a);
    gfx_sem_recorte();
    return;
  }
  if (vn == 0) {
    char msg[128];
    if (bcJogosDispN == 0 || bcSportFiltro < 0) {
      snprintf(msg, sizeof msg, "Nenhum jogo com transmiss\xc3\xa3o dispon\xc3\xadvel nos seus canais agora.");
    } else {
      snprintf(msg, sizeof msg, "Nenhum evento de %s dispon\xc3\xadvel nos seus canais.", bcEsporteNome(bcSportFiltro));
    }
    TxtLinha l = txt_linha_corta(TXT_CAPTION, msg, 160, 174, 192, 255, BC_JOGOS_W - 24.0f);
    txt_desenhar_alpha(l, BC_MAIN_X + (BC_JOGOS_W - (float)l.w) * 0.5f, listTop + 200.0f, a);
    gfx_sem_recorte();
    return;
  }

  for (int j = 0; j < vn; j++) {
    int absIdx = bcJogosVisivelIdx(j);
    const BcJogo *m = absIdx >= 0 ? &bcJogosPub[absIdx] : NULL;
    if (!m) continue;
    int aberto = (j == bcJogoAberto);
    int focCard = (bcZona == 1 && j == bcJogoSel && (!aberto || bcJogoChipSel < 0));
    float h = aberto ? BC_JOGO_H_ABERTO : BC_JOGO_H_FECHADO;
    float y = listTop + bcJogosYDe(j) - bcRolJogos;
    GfxRect card = { BC_MAIN_X, y, BC_JOGOS_W, h };

    if (y + h < listTop - 10.0f) continue;
    if (y > BC_GRID_BOT + 10.0f) break;

    if (a > 0.99f) {
      ponteiro_alvo_faixa(card.x, card.y, card.w, aberto ? BC_JOGO_H_FECHADO : h,
                          listTop, BC_GRID_BOT,
                          bcPonteiroJogoFocar, bcPonteiroJogoAtivar, j, 0);
    }

    tvVidro(card, 26.0f, focCard || aberto ? 0.62f : 0.40f, TV_AZUL, a);
    if (m->estado == BC_JOGO_VIVO) tvBloco(card, 26.0f, TV_MENTA, 0.07f * a);
    if (focCard) gfx_anel(card, 26.0f / card.h, 4.0f, 0.957f, 0.973f, 1.0f, a);

    // Cabecalho da liga + hora/status ao vivo
    {
      float lx = BC_MAIN_X + 22.0f;
      if (m->ligaLogo[0]) {
        guia_logo_desenhar(m->ligaLogo, m->liga,
                           (GfxRect){ lx, y + 14.0f, 26.0f, 26.0f }, 26.0f, 26.0f, 0.5f, a);
        lx += 36.0f;
      }
      {
        char ligaTit[112];
        if (!bcJogoEsporteEh(m, "futebol")) {
          snprintf(ligaTit, sizeof ligaTit, "%s \xc2\xb7 %s", bcEsporteNome(m->esporte), m->liga);
        } else {
          snprintf(ligaTit, sizeof ligaTit, "%s", m->liga);
        }
        TxtLinha lg = txt_linha_corta(TXT_CAPTION, ligaTit, 160, 178, 200, 255, 900.0f);
        txt_desenhar_alpha(lg, lx, y + 15.0f, a);
      }
      {
        char stBuf[40];
        int vivo = (m->estado == BC_JOGO_VIVO);
        int fim = (m->estado == BC_JOGO_FIM);
        if (vivo) snprintf(stBuf, sizeof stBuf, "\xe2\x97\x8f %s", m->status[0] ? m->status : "AO VIVO");
        else if (fim) snprintf(stBuf, sizeof stBuf, "%s", m->status[0] ? m->status : "FIM");
        else snprintf(stBuf, sizeof stBuf, "%s", m->hora);
        if (stBuf[0]) {
          TxtLinha st = txt_linha(TXT_CAPTION, stBuf,
                                  vivo ? 94 : (fim ? 148 : 244),
                                  vivo ? 234 : (fim ? 163 : 246),
                                  vivo ? 212 : (fim ? 184 : 252), 255);
          txt_desenhar_alpha(st, BC_MAIN_X + BC_JOGOS_W - 24.0f - (float)st.w, y + 15.0f, a);
        }
      }
    }

    // Times (casa e visitante)
    for (int t = 0; t < 2; t++) {
      const char *tn = t == 0 ? m->casa : m->fora;
      const char *tl = t == 0 ? m->casaLogo : m->foraLogo;
      const char *tp = t == 0 ? m->casaPlacar : m->foraPlacar;
      float ty = y + 54.0f + (float)t * 42.0f;
      if (!tn[0]) continue;
      if (tl[0]) {
        guia_logo_desenhar(tl, tn, (GfxRect){ BC_MAIN_X + 22.0f, ty + 2.0f, 30.0f, 30.0f }, 30.0f, 30.0f, 0.5f, a);
      } else {
        gfx_cor((GfxRect){ BC_MAIN_X + 26.0f, ty + 6.0f, 22.0f, 22.0f }, 0.5f, 1.0f, 1.0f, 1.0f, 0.14f * a);
      }
      {
        TxtLinha nl = txt_linha_corta(TXT_BODY, tn, 244, 246, 250, 255, BC_JOGOS_W - 180.0f);
        txt_desenhar_alpha(nl, BC_MAIN_X + 64.0f, ty + 2.0f, a);
      }
      if (tp[0]) {
        TxtLinha pl = txt_linha(TXT_HEADLINE, tp, 255, 255, 255, 255);
        txt_desenhar_alpha(pl, BC_MAIN_X + BC_JOGOS_W - 28.0f - (float)pl.w, ty, a);
      }
    }

    // Area expandida: CONFIRMADO NO EPG / PASSA NA TV EM
    if (aberto) {
      const BcJogoChip *chips = NULL;
      int nChips = bcJogoChipsObter(absIdx, &chips);
      int temConfirmado = (nChips > 0 && chips && chips[0].confirmadoEpg);
      float divY = y + 146.0f;
      float chipY = y + 162.0f;
      float cx = BC_MAIN_X + 22.0f;
      gfx_cor((GfxRect){ BC_MAIN_X + 22.0f, divY, BC_JOGOS_W - 44.0f, 1.0f }, 0.0f, 1.0f, 1.0f, 1.0f, 0.10f * a);
      {
        TxtLinha lb = txt_linha(TXT_MINI,
                                temConfirmado ? "\xe2\x9c\x93 CONFIRMADO NO EPG:" : "PASSA NA TV EM:",
                                temConfirmado ? 94 : 148,
                                temConfirmado ? 234 : 163,
                                temConfirmado ? 212 : 184, 255);
        txt_desenhar_alpha(lb, cx, chipY + 10.0f, a);
        cx += (float)lb.w + 16.0f;
      }
      if (nChips <= 0 || !chips) {
        TxtLinha vazio = txt_linha(TXT_MINI, "Transmiss\xc3\xa3o no Brasil n\xc3\xa3o confirmada na grade dos canais.", 148, 163, 184, 255);
        txt_desenhar_alpha(vazio, cx, chipY + 10.0f, a);
      } else {
        float cx0 = cx, larg = BC_MAIN_X + BC_JOGOS_W - 20.0f - cx, soma = 0.0f, ate = 0.0f;
        float topoFila = fmaxf(chipY - 5.0f, listTop - 8.0f);
        float baseFila = fminf(chipY + 45.0f, BC_GRID_BOT + 8.0f);
        for (int c = 0; c < nChips; c++) {
          char rot[112];
          bcJogoChipTexto(&chips[c], rot, sizeof rot);
          soma += (float)txt_linha_corta(TXT_CAPTION, rot, 226, 232, 240, 255, 320.0f).w + 38.0f;
          if (c == bcJogoChipSel) ate = soma;
        }
        cx -= bcFilaDesloc(soma - 10.0f, ate, larg);
        if (baseFila > topoFila) gfx_recorte(cx0 - 5.0f, topoFila, larg + 10.0f, baseFila - topoFila);
        for (int c = 0; c < nChips && baseFila > topoFila; c++) {
          const BcJogoChip *ch = &chips[c];
          GCanal *hit = ch->canal;
          int focChip = (bcZona == 1 && j == bcJogoSel && bcJogoChipSel == c);
          char rot[112];
          TxtLinha cl;
          float cw;
          GfxRect chip;
          bcJogoChipTexto(ch, rot, sizeof rot);
          cl = txt_linha_corta(TXT_CAPTION, rot,
                               ch->conflitoEpg ? 253 : (hit ? 153 : 226),
                               ch->conflitoEpg ? 230 : (hit ? 246 : 232),
                               ch->conflitoEpg ? 138 : (hit ? 228 : 240),
                               255, 320.0f);
          cw = (float)cl.w + 28.0f;
          if (cx + cw < cx0 || cx > cx0 + larg) { cx += cw + 10.0f; continue; }
          chip = (GfxRect){ cx, chipY, cw, 40.0f };
          if (a > 0.99f) {
            ponteiro_alvo_faixa(chip.x, chip.y, chip.w, chip.h, BC_GRID_TOP, BC_GRID_BOT,
                                bcPonteiroJogoChipFocar, bcPonteiroJogoChipAtivar, j * 32 + c, 0);
          }
          tvVidro(chip, 20.0f, 0.70f, TV_AZUL, a);
          if (ch->conflitoEpg) tvBloco(chip, 20.0f, 0xf59e0b, 0.16f * a);
          else if (hit) tvBloco(chip, 20.0f, TV_MENTA, 0.16f * a);
          if (focChip) {
            gfx_anel(chip, 0.5f, 4.0f, 0.957f, 0.973f, 1.0f, a);
          } else if (ch->conflitoEpg) {
            gfx_anel(chip, 0.5f, 1.2f, 0.961f, 0.620f, 0.043f, 0.65f * a);
          } else if (ch->confirmadoEpg) {
            gfx_anel(chip, 0.5f, 1.5f, 0.176f, 0.831f, 0.749f, 0.85f * a);
          } else if (hit) {
            gfx_anel(chip, 0.5f, 1.2f, 0.176f, 0.831f, 0.749f, 0.65f * a);
          } else {
            gfx_anel(chip, 0.5f, 1.0f, 1.0f, 1.0f, 1.0f, 0.14f * a);
          }
          txt_desenhar_alpha(cl, chip.x + 14.0f, chip.y + (chip.h - (float)cl.h) * 0.5f, a);
          cx += cw + 10.0f;
        }
        gfx_recorte(BC_MAIN_X - 8.0f, listTop - 8.0f, BC_JOGOS_W + 16.0f, BC_GRID_BOT - listTop + 16.0f);
      }
    }
  }

  // Rodape da fonte abaixo do ultimo card visivel
  {
    float fy = listTop + bcJogosYDe(vn) - bcRolJogos + 4.0f;
    if (fy >= listTop && fy < BC_GRID_BOT - 24.0f) {
      const char *fonteTxt = (bcJogosPubFonte == BC_JOGOS_FONTE_SERVIDOR)
        ? "Jogos e canais: BestCine (FutebolnaTV, ESPN e grade ao vivo)."
        : (bcJogosPubFonte == BC_JOGOS_FONTE_HIBRIDO)
          ? "Jogos e canais: FutebolnaTV e ESPN."
          : (bcJogosPubFonte == BC_JOGOS_FONTE_ESPN) ? "Placares e eventos: ESPN." : "Jogos e canais: FutebolnaTV.";
      TxtLinha ft = txt_linha(TXT_MINI, fonteTxt, 148, 163, 184, 255);
      txt_desenhar_alpha(ft, BC_MAIN_X + 6.0f, fy, a);
    }
  }
  gfx_sem_recorte();
}

#include "guia_tv_tiles.inc"
