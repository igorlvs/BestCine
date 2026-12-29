// Somente na grade horizontal. O ID sobrevive à troca da arena do catálogo.
// Não reter um GCanal* entre quadros.
static int bcAguardarLista, bcTentou;
static Uint32 bcDesde;
static char bcAlvo[sizeof previewId];

// Em Jogos de hoje, a prévia é do canal que transmite o jogo escolhido.
static GCanal *bcJogoCanal(void);
static GCanal *bcCanalEmFoco(void) {
  return bcCatSel == BC_CAT_JOGOS ? bcJogoCanal() : bcListaCanal(bcGridFoco);
}

static void bcFocarId(const char *id, int externo) {
  if (!id || !id[0]) return;
  // Assistiu a um jogo e voltou: continua na lista de jogos, no mesmo jogo.
  if (bcCatSel == BC_CAT_JOGOS) {
    GCanal *j = bcJogoCanal();
    if (j && j->id && !strcmp(j->id, id)) {
      if (externo) { bcZona = 1; bcAguardarLista = 0; }
      return;
    }
  }
  for (int pass = 0; pass < 2; ++pass) {
    int n = bcListaN();
    for (int i = 0; i < n; ++i) {
      GCanal *c = bcListaCanal(i);
      if (c && !strcmp(c->id, id)) {
        bcGridFoco = i;
        if (externo) { bcZona = 1; bcAguardarLista = 0; }
        return;
      }
    }
    if (!externo || bcCatSel == BC_CAT_TODOS || !canalPorId(id)) break;
    bcSelecionarCat(BC_CAT_TODOS);
  }
}

static int bcPodePrever(void) {
  return bcGradeAtiva() && !strcmp(app_tela_nome(), "guia") && bcZona == 1 &&
         !buscaEstado && !menu_aberto() && !wp_em_sala() &&
         !player_aberto() && !pediuCanal && !pedRestaurar &&
         (estado == G_PRONTO || estado == G_BAIXANDO);
}

static void bcSeguirFoco(Uint32 agora) {
  if (bcAguardarLista && nCanais > 0) {
    bcAguardarLista = 0;
    if (bcZona == 0 && bcListaN()) bcZona = 1;
  }
  if (bcZona == 1 && bcCatSel != BC_CAT_JOGOS && !bcListaN() && !bcAguardarLista)
    bcZona = 0;
  if (player_aberto() || pediuCanal || pedRestaurar) {
    bcAlvo[0] = 0; bcTentou = 0; pedPreview = 0;
    return;
  }
  GCanal *c = bcPodePrever() ? bcCanalEmFoco() : NULL;
  const char *id = c && c->id ? c->id : "";
  int mini = player_mini_no_guia_ativo();
  int mesmo = id[0] && mini && !strcmp(id, player_id_canal());
  if (strcmp(id, bcAlvo)) {
    snprintf(bcAlvo, sizeof bcAlvo, "%s", id);
    bcDesde = agora;
    bcTentou = 0;
  }
  // Não deixar áudio antigo sob o nome de outro canal ou por trás da busca.
  if (!mesmo && (mini || (pedPreview && !previewFocoEh(id)))) previewParar();
  if (!id[0] || mesmo || bcTentou || bcOkDesde || pedPararPreview) return;
  if (agora - bcDesde < G_PREVIEW_ESPERA_MS) return;
  bcTentou = 1; // Falha não cria um loop. Sair do tile e voltar tenta outra vez.
  previewPedir(c);
}
