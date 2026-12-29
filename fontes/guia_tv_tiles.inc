// Interface em coordenadas lógicas 1080p. A moldura e o destino de vídeo
// usam a mesma caixa. O foco sempre ganha um contorno além da cor.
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
  for (int i=0;i<4;i++) tvBloco((GfxRect){56+24*(i%2),58+24*(i/2),20,20},5,
                                 i==0 ? TV_MENTA : i==3 ? 0x507eff : 0x57bafc,a);
  tvTexto(TXT_ILHA_TITULO,"Guia de TV",118,80,232,TV_BRANCO,a,0);
  tvBloco((GfxRect){351,56,2,48},1,TV_SUB,.22f*a);
  tvTexto(TXT_HEADLINE,bcCatNome(bcCatSel),BC_MAIN_X+10,65,650,TV_BRANCO,a,0);
  if (bcCatSel==BC_CAT_JOGOS) snprintf(buf,sizeof buf,"%d jogos",bcCatContagem(bcCatSel));
  else if (estado==G_BAIXANDO) snprintf(buf,sizeof buf,"%s",nCanais?"Atualizando canais…":"Carregando canais…");
  else if (bcListaN()) snprintf(buf,sizeof buf,"%d de %d canais",bcGridFoco+1,bcListaN());
  else snprintf(buf,sizeof buf,"Sem canais");
  tvTexto(TXT_HERO_META,buf,BC_MAIN_X+10,102,660,TV_SUB,a,0);
  for (int i=0;i<2;i++) {
    int foco=bcZona==2 && bcTopoFoco==i;
    GfxRect r={1292+190*i,50,i?206:174,60};
    if (a>.99f) ponteiro_alvo_faixa(r.x,r.y,r.w,r.h,0,NV_TELA_H,
                                     bcPonteiroTopoFocar,bcPonteiroTopoAtivar,i,0);
    tvBloco(r,20,foco?0x3e5c89:TV_AZUL,a);
    if (foco) tvFoco(r,a);
    gfx_icone((GfxRect){r.x+22,67,26,26},i?"aj_rotate-cw":"aj_search",1,1,1,a);
    tvTexto(TXT_ILHA_NOME,i?"Atualizar":"Buscar",r.x+62,80,r.w-70,TV_BRANCO,a,0);
  }
  fmtHora(t,buf,sizeof buf);
  tvTexto(TXT_HEADLINE,buf,1702,80,162,TV_BRANCO,a,2);
}
static void tvCategorias(float a) {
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
      tvBloco(r,18,foco?0x3e5c89:0x163649,a);
      if (foco) tvFoco(r,a);
      else tvBloco((GfxRect){r.x+7,y+15,5,31},2.5f,TV_MENTA,a);
    }
    char cnt[20];
    snprintf(cnt,sizeof cnt,"%d",bcCatContagem(cat));
    unsigned cor=foco?TV_BRANCO:sel?TV_MENTA:0xd9e3f3;
    float nx=r.x+20;
    if (cat==BC_CAT_REC || cat==BC_CAT_JOGOS) {
      gfx_icone((GfxRect){nx,y+19,22,22},cat==BC_CAT_REC?"aj_clock":"aj_calendar",.8f,.94f,1,a);
      nx+=31;
    }
    tvTexto(sel?TXT_ILHA_NOME:TXT_CAPTION,cat==BC_CAT_REC?"Recentes":bcCatNome(cat),nx,y+30,r.x+r.w-68-nx,cor,a,0);
    if (cat!=BC_CAT_JOGOS || bcJogosPubPronto)
      tvTexto(TXT_ILHA_SEG,cnt,r.x+r.w-66,y+30,50,sel?cor:TV_SUB,a,2);
  }
  gfx_sem_recorte();
}
static void tvTile(GCanal *c, GfxRect r, int idx, time_t t, float a) {
  static const unsigned paleta[]={0x283c5b,0x393959,0x1b4049,0x503649,0x293655,0x30435a,0x423556,0x22424d};
  int foco=bcZona==1 && idx==bcGridFoco;
  unsigned tom=0;
  for (const unsigned char *p=(const unsigned char*)c->nome; *p; ++p) tom=tom*31+*p;
  tvBloco(r,19,foco?0x405f92:paleta[tom%8],a);
  if (!gfx_efeitos_minimos()) {
    gfx_luz_canto(r,19/r.h,r.w*.18f,0,r.w*.95f,.72f,.81f,1,.17f*a);
    gfx_anel(r,19/r.h,1.6f,.80f,.89f,1,.21f*a);
  }
  if (foco) tvFoco(r,bcOkDesde?.68f*a:a);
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
  float x=v.x, w=v.w;
  int exibir=c && bcZona==1 && !buscaEstado && !menu_aberto();
  int ativo=exibir && player_mini_no_guia_ativo() && !strcmp(c->id,player_id_canal());
  int pronto=ativo && video_pronto() && !player_carregando() && !player_janela_animando(NULL,NULL,NULL,NULL);
  if (pronto) {
    gfx_furo_raio(v,24/v.h);
    tvBloco((GfxRect){x+22,v.y+21,120,38},12,0xcb2444,a);
    tvTexto(TXT_ILHA_SEG,"AO VIVO",x+22,v.y+40,120,TV_BRANCO,a,1);
  } else {
    tvBloco(v,24,0x111e35,a);
    gfx_luz_canto(v,24/v.h,w*.5f,80,420,.15f,.42f,.84f,.29f*a);
    if (c) guia_logo_desenhar(logoDe(c),c->nome,(GfxRect){x+50,v.y+64,w-100,195},310,158,1,a);
    const char *msg=!c ? "Nenhum canal selecionado" : !exibir ? "Selecione um canal para ver a prévia" :
       wp_em_sala() ? "Prévia pausada durante a sessão em grupo" :
       ativo || pedPreview ? "Sintonizando…" : bcTentou ? "Prévia indisponível · OK para tentar assistir" : "Prévia ao vivo";
    tvTexto(TXT_ILHA_NOME,msg,x+24,v.y+v.h-70,w-48,TV_SUB,a,1);
  }
  gfx_anel(v,24/v.h,1.5f,1,1,1,.15f*a);
  if (!c) return;
  TvGrade g;
  tvAgora(c,t,&g);
  char buf[112];
  tvTexto(TXT_ILHA_TITULO,c->nome,x,586,w,TV_BRANCO,a,0);
  tvTexto(TXT_ILHA_SECAO,"AGORA",x,658,138,TV_MENTA,a,0);
  if (g.horario) {
    snprintf(buf,sizeof buf,"%s  –  %s",g.inicio,g.fim);
    tvTexto(TXT_DET_META2,buf,x+142,658,w-142,TV_SUB,a,2);
    tvBarra(x,749,w,8,g.fracao,a);
  }
  tvTexto(TXT_HEADLINE,g.nome?g.nome:"Programação indisponível",x,706,w,TV_BRANCO,a,0);
  EpgProg q;
  if (gProximo(c,t,0,&q) && q.titulo && *q.titulo) {
    fmtHora(q.ini,buf,sizeof buf);
    tvTexto(TXT_ILHA_SECAO,"A SEGUIR",x,823,190,TV_SUB,a,0);
    tvTexto(TXT_DET_META2,buf,x+200,823,w-200,TV_SUB,a,2);
    tvTexto(TXT_CALLOUT,q.titulo,x,871,w,TV_BRANCO,a,0);
  } else if (c->desc && g.nome) {
    const char *p=strpbrk(c->desc,"\r\n");
    if (p) {
      p+=strspn(p,"\r\n");
      char linha[256];
      snprintf(linha,sizeof linha,"%.*s",(int)strcspn(p,"\r\n"),p);
      tvTexto(TXT_DET_META,linha,x,828,w,TV_SUB,a,0);
    }
  }
}
static void tvAtalho(float x, float teclaW, const char *tecla, const char *acao, float w, float a) {
  tvBloco((GfxRect){x,1009,teclaW,42},12,0x253750,a);
  tvTexto(TXT_ILHA_SECAO,tecla,x,1030,teclaW,TV_BRANCO,a,1);
  tvTexto(TXT_ILHA_CORPO,acao,x+teclaW+14,1030,w,TV_SUB,a,0);
}
static void bcGradeDesenhar(float a, Uint32 agora) {
  time_t t=time(NULL);
  bcJogosSincronizar();
  bcAjustarFoco();
  tvBloco((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,0x080f1d,1);
  tvTopo(a,t);
  tvCategorias(a);
  if (bcCatSel==BC_CAT_JOGOS) bcDesenharJogos(a);
  else {
    int n=bcListaN();
    if (!n) {
      const char *msg=estado==G_BAIXANDO?"Carregando canais…":
        bcCatSel==BC_CAT_FAV?"Segure OK em um canal para adicioná-lo aqui.":
        bcCatSel==BC_CAT_REC?"Os últimos canais assistidos aparecerão aqui.":"Nenhum canal nesta categoria.";
      tvTexto(TXT_DET_META,msg,BC_MAIN_X,340,780,TV_SUB,a,1);
    } else {
      gfx_recorte(BC_MAIN_X-8,BC_GRID_TOP-7,798,BC_GRID_BOT-BC_GRID_TOP+14);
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
  tvBloco((GfxRect){56,992,1808,2},1,TV_SUB,.15f*a);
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
  tvAtalho(1552,104,"Voltar","Sair",108,a);
  buscaDesenhar(agora);
}
