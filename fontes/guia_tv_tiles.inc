// Interface em coordenadas lógicas 1080p. A moldura e o destino de vídeo
// usam a mesma caixa. O foco sempre ganha um contorno além da cor.
// O que está em movimento no guia: o tile que ganha foco cresce, o que perde
// volta, e a luz do fundo caminha para o tom do canal.
static struct {
  Uint32 antes; int foco, solto; char canal[80];
  float sobe, desce, r, g, b, info;
} tvMov = {0,-1,-1,"",1,0,.25f,.42f,.72f,1};
static const unsigned tvPaleta[8]={0x5b86c9,0x7f7fd0,0x46a7ad,0xc07a96,0x5a78cf,0x6b94c4,0x9a78bf,0x4aa0a0};
static unsigned tvTom(const char *nome) {
  unsigned tom=0;
  for (const unsigned char *p=(const unsigned char*)nome; p && *p; ++p) tom=tom*31+*p;
  return tvPaleta[tom%8];
}
static void tvAndar(GCanal *c, Uint32 agora) {
  int novo=!tvMov.antes || agora-tvMov.antes>400, semMov=ajustes_animacoes_reduzidas();
  float dt=novo?0:fminf(.05f,(agora-tvMov.antes)/1000.f), k;
  int foco=bcZona==1?bcGridFoco:-1;
  unsigned tom=c?tvTom(c->nome):0x406bb8;
  tvMov.antes=agora?agora:1;
  if (foco!=tvMov.foco) { tvMov.solto=tvMov.foco; tvMov.desce=tvMov.sobe; tvMov.foco=foco; tvMov.sobe=0; }
  if (strncmp(tvMov.canal,c?c->nome:"",sizeof tvMov.canal-1)) {
    snprintf(tvMov.canal,sizeof tvMov.canal,"%s",c?c->nome:""); tvMov.info=0;
  }
  if (novo || semMov) { tvMov.sobe=tvMov.info=1; tvMov.desce=0; }
  else {
    tvMov.sobe=anim_mola(tvMov.sobe,1,dt,20);
    tvMov.desce=anim_mola(tvMov.desce,0,dt,16);
    tvMov.info=anim_mola(tvMov.info,1,dt,11);
  }
  k=novo?1:1-expf(-dt*4);
  tvMov.r+=(((tom>>16)&255)/255.f-tvMov.r)*k;
  tvMov.g+=(((tom>>8)&255)/255.f-tvMov.g)*k;
  tvMov.b+=((tom&255)/255.f-tvMov.b)*k;
}
static void tvFundo(void) {
  GfxRect tela={0,0,NV_TELA_W,NV_TELA_H};
  tvBloco(tela,0,0x070a15,1);
  if (gfx_efeitos_minimos()) return;
  gfx_luz_canto(tela,0,NV_TELA_W*.80f,NV_TELA_H*.22f,980,tvMov.r,tvMov.g,tvMov.b,.40f);
  gfx_luz_canto(tela,0,NV_TELA_W*.36f,NV_TELA_H*1.02f,900,.42f,.40f,.74f,.26f);
  gfx_luz_canto(tela,0,NV_TELA_W*.03f,NV_TELA_H*.10f,760,.30f,.62f,.68f,.24f);
}
static void tvBarra(float x, float y, float w, float h, float p, float a) {
  tvBloco((GfxRect){x,y,w,h},h*.5f,TV_BRANCO,.21f*a);
  tvBloco((GfxRect){x,y,fmaxf(h,w*anim_clamp(p,0,1)),h},h*.5f,TV_MENTA,a);
}
typedef struct {
  const char *nome;
  char texto[256], inicio[16], fim[16];
  float fracao;
  int horario;
} TvGrade;
static void tvAgora(GCanal *c, time_t t, TvGrade *g) {
  EpgProg ep;
  memset(g,0,sizeof *g);
  int idx = epgDo(c), off = fusoDe(c);
  if (idx >= 0 && epg_agora(idx,t-off,&ep) && ep.titulo && *ep.titulo) {
    g->nome=ep.titulo;
    if (ep.fim>ep.ini) {
      fmtHora(ep.ini+off,g->inicio,sizeof g->inicio);
      fmtHora(ep.fim+off,g->fim,sizeof g->fim);
      g->fracao=(float)(t-off-ep.ini)/(ep.fim-ep.ini);
      g->horario=1;
    }
  } else {
    const char *d=bcDescProgramacao(c);
    if (d) {
      g->horario=bcExtrairEpgBarra(d,t,g->texto,sizeof g->texto,g->inicio,sizeof g->inicio,
                                   g->fim,sizeof g->fim,&g->fracao);
      if (!g->horario) snprintf(g->texto,sizeof g->texto,"%.*s",(int)strcspn(d,"\r\n"),d);
      if (*g->texto) g->nome=g->texto;
    }
  }
}

static void tvTopo(float a, time_t t) {
  char buf[96];
  tvTexto(TXT_ILHA_TITULO,"Guia de TV",60,80,290,TV_BRANCO,a,0);
  tvTexto(TXT_HEADLINE,bcCatNome(bcCatSel),BC_MAIN_X+10,65,650,TV_BRANCO,a,0);
  if (bcCatSel==BC_CAT_JOGOS) snprintf(buf,sizeof buf,"%d jogos",bcCatContagem(bcCatSel));
  else if (estado==G_BAIXANDO) snprintf(buf,sizeof buf,"%s",nCanais?"Atualizando canais…":"Carregando canais…");
  else if (bcListaN()) snprintf(buf,sizeof buf,"%d de %d canais",bcGridFoco+1,bcListaN());
  else snprintf(buf,sizeof buf,"Sem canais");
  tvTexto(TXT_HERO_META,buf,BC_MAIN_X+10,102,660,TV_SUB,a,0);
  for (int i=0;i<2;i++) {
    int foco=bcZona==2 && bcTopoFoco==i;
    GfxRect r={1292+BC_LARGO+BC_EXTRA+190*i,50,i?206:174,60};
    if (a>.99f) ponteiro_alvo_faixa(r.x,r.y,r.w,r.h,0,NV_TELA_H,
                                     bcPonteiroTopoFocar,bcPonteiroTopoAtivar,i,0);
    if (foco) { tvBloco(r,30,TV_GELO,a); }
    else tvVidro(r,30,.55f,TV_AZUL,a);
    float ic=foco?.075f:1;
    gfx_icone((GfxRect){r.x+24,67,26,26},i?"aj_rotate-cw":"aj_search",ic,ic,ic,a);
    tvTexto(TXT_ILHA_NOME,i?"Atualizar":"Buscar",r.x+64,80,r.w-72,foco?TV_TINTA:TV_BRANCO,a,0);
  }
  fmtHora(t,buf,sizeof buf);
  tvTexto(TXT_HEADLINE,buf,1702+BC_LARGO+BC_EXTRA,80,162,TV_BRANCO,a,2);
}
static void tvCategorias(float a) {
  tvFolha((GfxRect){BC_SIDE_X-14,BC_CAT_TOP-16,BC_SIDE_W+28,BC_CAT_BOT-BC_CAT_TOP+32},32,a);
  gfx_recorte(BC_SIDE_X-8,BC_CAT_TOP-7,BC_SIDE_W+16,BC_CAT_BOT-BC_CAT_TOP+14);
  for (int i=0;i<bcTotalCats();i++) {
    float y=BC_CAT_TOP+i*(BC_CAT_ROW+BC_CAT_GAP)-bcRolCat;
    if (y+BC_CAT_ROW<BC_CAT_TOP-6) continue;
    if (y>BC_CAT_BOT+6) break;
    int cat=bcCatNaPos(i), sel=cat==bcCatSel, foco=sel&&bcZona==0;
    GfxRect r={BC_SIDE_X,y,BC_SIDE_W,BC_CAT_ROW};
    if (a>.99f) ponteiro_alvo_faixa(r.x,y,r.w,r.h,BC_CAT_TOP,BC_CAT_BOT,
                                     bcPonteiroCatFocar,bcPonteiroCatAtivar,i,0);
    if (sel) {
      if (foco) tvBloco(r,20,TV_GELO,a);
      else {
        tvBloco(r,20,TV_BRANCO,.13f*a);
        tvBloco((GfxRect){r.x+7,y+BC_CAT_ROW*.5f-14,5,28},2.5f,TV_MENTA,a);
      }
    }
    char cnt[20];
    snprintf(cnt,sizeof cnt,"%d",bcCatContagem(cat));
    unsigned cor=foco?TV_TINTA:sel?TV_BRANCO:0xd9e3f3;
    float nx=r.x+20;
    if (cat==BC_CAT_REC || cat==BC_CAT_JOGOS) {
      gfx_icone((GfxRect){nx,y+19,22,22},cat==BC_CAT_REC?"aj_clock":"aj_calendar",foco?.07f:.8f,foco?.075f:.94f,foco?.086f:1,a);
      nx+=31;
    }
    tvTexto(sel?TXT_ILHA_NOME:TXT_CAPTION,cat==BC_CAT_REC?"Recentes":bcCatNome(cat),nx,y+30,r.x+r.w-68-nx,cor,a,0);
    if (cat!=BC_CAT_JOGOS || bcJogosPubPronto)
      tvTexto(TXT_ILHA_SEG,cnt,r.x+r.w-66,y+30,50,sel?cor:TV_SUB,a,2);
  }
  gfx_sem_recorte();
}
static void tvTile(GCanal *c, GfxRect r, int idx, time_t t, float a) {
  float f=idx==tvMov.foco?tvMov.sobe:idx==tvMov.solto?tvMov.desce:0, raio=22;
  unsigned tom=tvTom(c->nome);
  r.x-=5*f; r.y-=5*f; r.w+=10*f; r.h+=10*f;
  // Vidro tingido de leve pela cor do canal, com a luz entrando por cima.
  tvVidro(r,raio,.38f+.30f*f,TV_AZUL,a);
  tvBloco(r,raio,tom,(.15f+.20f*f)*a);
  if (!gfx_efeitos_minimos())
    gfx_luz_canto(r,raio/r.h,r.w*.5f,0,r.w*.80f,1,1,1,(.07f+.12f*f)*a);
  if (f>.01f) gfx_anel(r,raio/r.h,4,.957f,.973f,1,f*(bcOkDesde && idx==tvMov.foco?.62f:1)*a);
  guia_logo_desenhar(logoDe(c),c->nome,(GfxRect){r.x+22,r.y+9,r.w-44,88},174,77,1,a);
  if (c->fav) tvTexto(TXT_ILHA_NOME,"★",r.x+r.w-38,r.y+23,32,0xffdc61,a,1);
  TvGrade g;
  tvAgora(c,t,&g);
  tvTexto(TXT_ILHA_NOME,c->nome,r.x+16,r.y+116,r.w-32,TV_BRANCO,a,0);
  const char *nome=g.nome?g.nome:(c->cat>=0 && c->cat<nCats ? cats[c->cat].nome:"TV ao vivo");
  tvTexto(TXT_HERO_META,nome,r.x+16,r.y+148,r.w-32,0xe1eaf9,a,0);
  if (g.horario) tvBarra(r.x+16,r.y+172,r.w-32,5,g.fracao,a);
}
static void tvPainel(GCanal *c, time_t t, float a) {
  GfxRect v=bcJanela();
  float x=v.x, w=v.w, af=a, d=v.h-378;
  tvFolha((GfxRect){v.x-18,v.y-18,v.w+36,BC_CAT_BOT+16-v.y+18},36,a);
  int exibir=c && bcZona==1 && !buscaEstado && !menu_aberto();
  int ativo=exibir && player_mini_no_guia_ativo() && !strcmp(c->id,player_id_canal());
  int pronto=ativo && video_pronto() && !player_carregando() && !player_janela_animando(NULL,NULL,NULL,NULL);
  if (pronto) {
    gfx_furo_raio(v,24/v.h);
    tvBloco((GfxRect){x+22,v.y+21,120,38},19,0xcb2444,a);
    tvTexto(TXT_ILHA_SEG,"Ao vivo",x+22,v.y+40,120,TV_BRANCO,a,1);
  } else {
    tvBloco(v,24,0x0b1222,.62f*a);
    gfx_luz_canto(v,24/v.h,w*.5f,v.h*.32f,460,tvMov.r,tvMov.g,tvMov.b,.42f*a);
    if (c) guia_logo_desenhar(logoDe(c),c->nome,(GfxRect){x+50,v.y+64,w-100,195},310,158,1,a);
    int jogos=bcCatSel==BC_CAT_JOGOS;
    const char *msg=!c ? (jogos ? "Transmissão não encontrada nos seus canais" : "Nenhum canal selecionado") :
       !exibir ? (jogos ? "Selecione um jogo para ver a prévia" : "Selecione um canal para ver a prévia") :
       wp_em_sala() ? "Prévia pausada durante a sessão em grupo" :
       ativo || pedPreview ? "Sintonizando…" : bcTentou ? "Prévia indisponível · OK para tentar assistir" : "Prévia ao vivo";
    tvTexto(TXT_ILHA_NOME,msg,x+24,v.y+v.h-70,w-48,TV_SUB,a,1);
  }
  gfx_anel(v,24/v.h,1.5f,1,1,1,.15f*a);
  if (!c) return;
  TvGrade g;
  tvAgora(c,t,&g);
  char buf[112];
  a=af*tvMov.info;                 // troca de canal: o texto entra, sem corte seco
  tvTexto(TXT_ILHA_TITULO,c->nome,x,586+d,w,TV_BRANCO,a,0);
  tvTexto(TXT_ILHA_SECAO,"Agora",x,658+d,138,TV_MENTA,a,0);
  if (g.horario) {
    snprintf(buf,sizeof buf,"%s  –  %s",g.inicio,g.fim);
    tvTexto(TXT_DET_META2,buf,x+142,658+d,w-142,TV_SUB,a,2);
    tvBarra(x,749+d,w,8,g.fracao,a);
  }
  tvTexto(TXT_HEADLINE,g.nome?g.nome:"Programação indisponível",x,706+d,w,TV_BRANCO,a,0);
  EpgProg q;
  if (gProximo(c,t,0,&q) && q.titulo && *q.titulo) {
    fmtHora(q.ini,buf,sizeof buf);
    tvTexto(TXT_ILHA_SECAO,"A seguir",x,823+d,190,TV_SUB,a,0);
    tvTexto(TXT_DET_META2,buf,x+200,823+d,w-200,TV_SUB,a,2);
    tvTexto(TXT_CALLOUT,q.titulo,x,871+d,w,TV_BRANCO,a,0);
  } else if (c->desc && g.nome) {
    const char *p=strpbrk(c->desc,"\r\n");
    if (p) {
      p+=strspn(p,"\r\n");
      char linha[256];
      snprintf(linha,sizeof linha,"%.*s",(int)strcspn(p,"\r\n"),p);
      tvTexto(TXT_DET_META,linha,x,828+d,w,TV_SUB,a,0);
    }
  }
}
static void tvAtalho(float x, float teclaW, const char *tecla, const char *acao, float w, float a) {
  tvVidro((GfxRect){x,1009,teclaW,42},14,.6f,0x253750,a);
  tvTexto(TXT_ILHA_SECAO,tecla,x,1030,teclaW,TV_BRANCO,a,1);
  tvTexto(TXT_ILHA_CORPO,acao,x+teclaW+14,1030,w,TV_SUB,a,0);
}
static void bcGradeDesenhar(float a, Uint32 agora) {
  time_t t=time(NULL);
  bcJogosSincronizar();
  bcAjustarFoco();
  tvAndar(bcCanalEmFoco(),agora);
  tvFundo();
  tvTopo(a,t);
  tvCategorias(a);
  if (bcCatSel==BC_CAT_JOGOS) { bcDesenharJogos(a); tvPainel(bcCanalEmFoco(),t,a); }
  else {
    int n=bcListaN();
    if (!n) {
      const char *msg=estado==G_BAIXANDO?"Carregando canais…":
        bcCatSel==BC_CAT_FAV?"Segure OK em um canal para adicioná-lo aqui.":
        bcCatSel==BC_CAT_REC?"Os últimos canais assistidos aparecerão aqui.":"Nenhum canal nesta categoria.";
      tvTexto(TXT_DET_META,msg,BC_MAIN_X,340,780,TV_SUB,a,1);
    } else {
      gfx_recorte(BC_MAIN_X-8,BC_GRID_TOP-7,798+BC_LARGO,BC_GRID_BOT-BC_GRID_TOP+14);
      float passo=BC_CARD_H+BC_GAP_Y;
      int ini=(int)fmaxf(0,floorf(bcRolGrid/passo));
      for (int i=ini*BC_COLS;i<n;i++) {
        float y=BC_GRID_TOP+(i/BC_COLS)*passo-bcRolGrid;
        if (y>BC_GRID_BOT+6) break;
        GCanal *c=bcListaCanal(i);
        if (!c) continue;
        GfxRect r={BC_MAIN_X+(i%BC_COLS)*(BC_CARD_W+BC_GAP_X),y,BC_CARD_W,BC_CARD_H};
        if (a>.99f) {
          ponteiro_alvo_faixa(r.x,r.y,r.w,r.h,BC_GRID_TOP,BC_GRID_BOT,bcPonteiroCardFocar,bcPonteiroCardAtivar,i,0);
          ponteiro_alvo_segurar(bcPonteiroCardFocar);
        }
        tvTile(c,r,i,t,a);
      }
      gfx_sem_recorte();
    }
    tvPainel(bcCanalEmFoco(),t,a);
  }
  if (bcZona==0) {
    tvAtalho(388,64,"▶","Ver canais",210,a);
    tvAtalho(720,94,"▲ ▼","Mudar categoria",290,a);
  } else if (bcZona==2) {
    tvAtalho(388,68,"OK","Selecionar",220,a);
    tvAtalho(720,72,"▼","Voltar à lista",275,a);
  } else if (bcCatSel==BC_CAT_JOGOS) {
    tvAtalho(388,68,"OK",bcZona==3?"Filtrar esporte":"Expandir ou assistir",270,a);
    tvAtalho(806,90,"◀ ▶",bcZona==3?"Trocar esporte":"Trocar canal",230,a);
  } else {
    tvAtalho(172,68,"OK","Assistir",170,a);
    tvAtalho(430,156,"Segure OK","Favoritar",155,a);
    tvAtalho(802,64,"◀","Categorias",165,a);
    tvAtalho(1110,64,"▲","Buscar e atualizar",260,a);
  }
  tvAtalho(1552+BC_LARGO+BC_EXTRA,104,"Voltar","Sair",108,a);
  buscaDesenhar(agora);
}
