// O que abre por cima da Home e do Mosaico quando a pessoa segura OK num título:
//   • o menu flutuante: o título no centro e seis ações em volta dele;
//   • a roleta: as categorias numa roda de vidro, com o sorteio no meio;
//   • o sorteio: o mural corre sozinho e para num título da categoria.
// Nenhum dos três guarda ponteiro do catálogo nem do mural: só cópias curtas.
int  bc_ctx_estado(int indice, int *salvo, int *visto);
int  bc_ctx_fazer(int indice, int qual);
int  bc_iris_foco(GfxRect r, float raio, float esp, float a);
void bc_iris(GfxRect r, float raio, float esp, float forca, float a);
int  ajustes_vidro_iris(void);
void bc_roda(float cx, float cy, float r0, float r1, float passo, float giro, float salto, float a);
float bc_vidro_tinta(void);
int  ajustes_ok_segurar(void);
int  ajustes_vidro_tipo(void);
int  menu_aberto(void);
int  reacao_aberta(void);
int  reacao_evento(const SDL_Event *e, int controlesVisiveis);
int  reacao_detalhe_abrir(const CatItem *ci);
void reacao_detalhe_dica(const CatItem *ci, float a);
int  reacao_nota(const char *imdb);

enum { FL_VER, FL_LISTA, FL_NOTA, FL_SORTEAR, FL_CATEGORIAS, FL_VISTO, FL_MAIS, FL_N };
static struct {
  int aberto, foco, soltar, ok, daHome, disco;
  float anim, vAnim, fa[FL_N], x, y, vx, vy, dip;
  // O título, copiado: a home e o mural podem trocar tudo por baixo.
  char id[24], titulo[160], meta[96], genero[96]; char *capa;
  long tmdb; int serie;
  GfxRect origem;
  // Título fora do catálogo: a ficha é pedida ao abrir; a ação escolhida espera.
  int pedido, espera, falhou; float tempo;
  int salvo, visto, nota; unsigned lido;
  const char *aviso; float avisoT;
  int notando; float notaFim;
} fl;
static struct {
  int aberto, nivel, soltar, ok, n, lista[BC_NTEMA+1], alvo, tipo, aplicado;
  float anim, vAnim, rol, vRol, parado, hub, chega;
} rt;
static struct { int fase, dir, feitos, n, linha; float t, dur; } so;   // fase: 1 espera títulos, 2 corre
static int fl_soltando;   // o OK que abriu ainda está apertado

int bc_sobre_ativo(void) { return fl.aberto || rt.aberto || so.fase || fl.notando; }
static int flIndice(void) { return fl.id[0] ? cat_indice_por_imdb(fl.id) : -1; }
static float flSemMov(void) { return ajustes_animacoes_reduzidas(); }

// --- o título do menu --------------------------------------------------------
static void flLer(void) {
  int i=flIndice(); const CatItem *ci=i<0?NULL:cat_item_exato(i);
  fl.salvo=fl.visto=fl.nota=0;
  if(!ci) return;
  bc_ctx_estado(i,&fl.salvo,&fl.visto);
  fl.nota=reacao_nota(ci->imdb);
}
static void flPreencher(const char *id,const char *titulo,const char *meta,const char *genero,const char *capa,long tmdb,int serie) {
  snprintf(fl.id,sizeof fl.id,"%s",id?id:"");
  snprintf(fl.titulo,sizeof fl.titulo,"%s",titulo?titulo:"");
  snprintf(fl.meta,sizeof fl.meta,"%s",meta?meta:"");
  snprintf(fl.genero,sizeof fl.genero,"%s",genero?genero:"");
  free(fl.capa); fl.capa=strdup(capa?capa:"");
  fl.tmdb=tmdb; fl.serie=serie;
}
static void diZerar(void);
int bc_gomo_vale(void);
static void flMostrar(GfxRect r,int daHome,int soltar) {
  int pedido=fl.pedido;                      // um pedido antigo ainda precisa ser engolido
  fl.aberto=1; fl.foco=FL_VER; fl.soltar=soltar; fl.ok=0; fl.daHome=daHome; fl.origem=r;
  fl.x=fl.y=fl.vx=fl.vy=0; fl.vAnim=0; if(!fl.anim) memset(fl.fa,0,sizeof fl.fa);
  fl.espera=-1; fl.falhou=0; fl.tempo=0; fl.aviso=NULL; fl.avisoT=0; fl.pedido=pedido;
  bc.ok=0; bc.passo++;
  flLer();
  fl.disco=ajustes_ok_segurar()==3 && bc_gomo_vale();
  if(fl.disco) diZerar();
}
static int flAbrirMosaico(int soltar) {
  const BcFilme *f=bcAtual(); int i=bcIndiceCatalogo(f);
  if(!f) return 0;
  flPreencher(i>=0?f->id:"",f->titulo,f->meta,f->genero,*f->capa?f->capa:f->cena,f->tmdb,f->serie);
  flMostrar(bcCirculo(NV_TELA_W*.5f,bcY(0),270*bcEscala()),0,soltar);
  return 1;
}
// Da Home: 1 quando o cartão é um filme ou série; o resto segue no menu do app.
static int flAbrirHome(int indice,int soltar) {
  const CatItem *ci=indice<0?NULL:cat_item_exato(indice);
  const char *capa;
  GfxRect r=itemFoco.rect;
  if(!ci || !ci->imdb[0] || (strcmp(ci->tipo,"movie") && strcmp(ci->tipo,"series"))) return 0;
  if(!temItemFoco || r.w<=0 || r.w>NV_TELA_W*.6f) r=(GfxRect){NV_TELA_W*.5f-1,NV_TELA_H*.48f-1,2,2};
  capa=arte_por_formato(ci,0);
  flPreencher(ci->imdb,ci->titulo,ci->meta,ci->genero,capa&&*capa?capa:ci->backdrop,ci->tmdb,!strcmp(ci->tipo,"series"));
  flMostrar(r,1,soltar);
  return 1;
}
static float bcDiscoAbre(void) { return fl.disco?anim_clamp(fl.anim*1.6f,0,1):0; }
static void flFechar(void) { fl.aberto=0; fl.ok=0; fl.espera=-1; }

// O gênero do título casa com uma categoria da roleta; -1 quando nenhuma serve.
static int bcTemaDoGenero(const char *g,int tipo) {
  if(!g || !*g) return -1;
  for(int t=0;t<BC_NTEMA;t++) if(bcTemaVale(t,tipo) && strstr(g,BC_TEMA[t].nome)) return t;
  return -1;
}
static int flTema(void) {
  if(bc.ativo && bc.tema>=0) return bc.tema;
  return fl.daHome?bcTemaDoGenero(fl.genero,bcGosto.tipo):-1;
}

// --- o sorteio ---------------------------------------------------------------
static void soParar(void) { so.fase=0; bc.deslize=bc.vDeslize=0; }
static void soComecar(int tema,int tipo) {
  if(!bc.ativo) bc_mosaico(1);
  bcFiltrar(tema,tipo);
  fl.aberto=rt.aberto=0;
  memset(&so,0,sizeof so);
  so.fase=1; so.dir=bcMistura(SDL_GetTicks()+(++bcSorteio)*40503u)&1?1:-1;
}
// Escolhe onde parar: entre 9 e 16 colunas adiante, numa trilha qualquer. A
// ordem do mural já é sorteada; aqui só entra o que a categoria trouxe.
static int soEscolher(void) {
  unsigned x=bcMistura(SDL_GetTicks()*2654435761u+(++bcSorteio));
  int quer=9+(int)(x%8u), linha=(int)((x>>8)%BC_TRILHAS);
  for(int lado=0;lado<2;lado++) {
    int dir=lado?-so.dir:so.dir, ate=0;
    for(int k=1;k<=quer;k++) { if(!bcEntregar(bc.col+dir*k)) break; ate=k; }
    for(int k=ate;k>=(bcAcabou()?1:5);k--) for(int t=0;t<BC_TRILHAS;t++) {
      int l=(linha+t)%BC_TRILHAS;
      if(!bcFilme(l,bc.col+dir*k)) continue;
      so.dir=dir; so.n=k; so.linha=l; return 1;
    }
  }
  return 0;
}
static void soAtualizar(float dt) {
  if(!so.fase) return;
  if(!bc.ativo) { so.fase=0; return; }
  so.t+=dt;
  if(so.fase==1) {
    if(so.t<.25f) return;                    // o OK e a roleta saem primeiro
    if(soEscolher()) {
      int l=so.linha-bc.linha;
      if(l>BC_TRILHAS/2) l-=BC_TRILHAS; if(l<-BC_TRILHAS/2) l+=BC_TRILHAS;
      bc.deslize+=((so.linha&1)-(bc.linha&1))*.5f; bc.linha=so.linha; bc.subida=anim_clamp((float)l,-1.2f,1.2f);
      so.fase=2; so.t=0; so.feitos=0; so.dur=flSemMov()?0:1.15f+.075f*so.n;
      bc.rumo=(float)so.dir; bc.passo++;
    } else if(so.t>14) { so.fase=0; bc.limite=0; }
    return;
  }
  // Corre e assenta: rápido no começo, bem devagar no fim, como uma roda.
  float k=so.dur>0?anim_clamp(so.t/so.dur,0,1):1, p=so.n*(1-powf(1-k,3.2f));
  int passo=(int)floorf(p+.5f);
  while(so.feitos<passo) { bc.col+=so.dir; so.feitos++; bc.tamanho=0; bc.parado=0; bcDistribuir(); }
  bc.deslize=(passo-p)*so.dir; bc.vDeslize=0;
  // A arte de quem vai ganhar já vem sendo pedida enquanto a roda corre.
  { const BcFilme *g=bcFilme(so.linha,bc.col+so.dir*(so.n-so.feitos)); if(g && *bcArte(g)) (void)tex_obter_larg_qualquer(bcArte(g),240); }
  if(k>=1) { so.fase=0; bc.deslize=0; bc.tamanho=0; flAbrirMosaico(0); }
}

// --- a roleta ----------------------------------------------------------------
static void rtLista(int tema) {
  rt.n=0; rt.alvo=0;
  for(int i=0;i<=BC_NTEMA;i++) if(bcTemaVale(i-1,rt.tipo)) { if(i==tema+1) rt.alvo=rt.n; rt.lista[rt.n++]=i; }
}
static int rtTema(void) { int k=((rt.alvo%rt.n)+rt.n)%rt.n; return rt.lista[k]-1; }
static void rtAbrir(int tema,int soltar) {
  bcLerGosto();
  rt.tipo=bcGosto.tipo; rtLista(tema);
  rt.aberto=1; rt.nivel=0; rt.soltar=soltar; rt.ok=0; rt.vAnim=0; rt.parado=0; rt.aplicado=1;
  rt.vRol=0; rt.rol=flSemMov()?rt.alvo:rt.alvo-2.2f;      // chega girando
  fl.aberto=0; bc.ok=0; bc.passo++;
}
static void rtAplicar(void) {
  int tema=rtTema();
  if(!bc.ativo) bc_mosaico(1);
  bcFiltrar(tema,rt.tipo); rt.aplicado=1;
}
static void rtTipo(int d) {
  int tema=rtTema();
  rt.tipo=(rt.tipo+d+3)%3;
  if(!bcTemaVale(tema,rt.tipo)) tema=-1;
  rtLista(tema); rt.rol=rt.alvo; rt.vRol=0; rt.parado=0; rt.aplicado=0;
}
static void rtOk(void) {
  if(rt.nivel) { soComecar(rtTema(),rt.tipo); return; }
  rtAplicar(); rt.aberto=0;
}
static void rtTecla(SDL_Keycode k) {
  if(k==SDLK_LEFT || k==SDLK_RIGHT) {
    int d=k==SDLK_LEFT?-1:1;
    if(rt.nivel) rtTipo(d); else { rt.alvo+=d; rt.parado=0; rt.aplicado=0; }
  } else if(k==SDLK_DOWN) rt.nivel=1;
  else if(k==SDLK_UP) rt.nivel=0;
}

// --- as ações ----------------------------------------------------------------
static void flAvisar(const char *t) { fl.aviso=t; fl.avisoT=2.6f; }
static void flPedir(void) {
  if(fl.pedido || fl.tmdb<=0 || desc_titulo_buscando()) return;
  desc_pedir_titulo_semente("",fl.tmdb,fl.serie?"series":"movie",fl.titulo,fl.meta,fl.capa);
  fl.pedido=1; fl.tempo=0;
}
// O núcleo avisa que uma ficha pedida entrou no catálogo. 1 = era nossa.
int bc_titulo_chegou(int idx) {
  const CatItem *ci;
  if(!fl.pedido) return 0;
  fl.pedido=0;
  ci=idx<0?NULL:cat_item_exato(idx);
  if(ci && fl.aberto && !fl.id[0] && (ci->tmdb==fl.tmdb || !strcmp(ci->titulo,fl.titulo))) {
    snprintf(fl.id,sizeof fl.id,"%s",ci->imdb);
    flLer();
  }
  return 1;
}
static void flPublicar(int i,int tocar) {
  const CatItem *ci=cat_item_exato(i);
  if(!ci) return;
  ancoraFoco=fl.origem; temAncoraFoco=1; temCartaoFoco=0;
  itemFoco.indice=i; itemFoco.rect=fl.origem; itemFoco.arte=arte_por_formato(ci,0);
  itemFoco.titulo=ci->titulo; itemFoco.genero=ci->genero; itemFoco.meta=ci->meta;
  publicarItemFoco();
  if(tocar) pedidoTocar=1; else pedidoAbrir=1;
}
enum { FL_FICHA=FL_N };
static struct {
  int sub, foco, visto, tecla, giro, dono, nivel, lado;   // dono = de quem é o anel de fora; nivel 1 = a bolha, na roleta
  float a, va, pos, vpos, fa[4], texto, luz, vLuz, brilho, hub;
  char g[96], p[128], ag[96], ap[128];                     // o que a bolha diz e o que ela dizia
} di;
static void diOk(void);
static void diAndar(int dx,int dy);
static void diAtualizar(float dt);
static void flFazer(int acao) {
  int i;
  if(acao==FL_SORTEAR) { soComecar(flTema(),bcGosto.tipo); return; }
  if(acao==FL_CATEGORIAS) { rtAbrir(flTema(),0); return; }
  if(acao==FL_MAIS) { flFechar(); fl.anim=0; bcMenuClassico(); return; }
  i=flIndice();
  if(i<0) { fl.espera=acao; fl.falhou=0; fl.tempo=0; flPedir(); return; }   // a ficha ainda vem
  if(acao==FL_VER || acao==FL_FICHA) { flPublicar(i,acao==FL_VER); flFechar(); return; }
  if(acao==FL_NOTA) {
    if(reacao_detalhe_abrir(cat_item_exato(i))) { flFechar(); fl.notando=1; fl.notaFim=0; }
    else flAvisar("Este título ainda não aceita nota");
    return;
  }
  i=bc_ctx_fazer(i,acao==FL_LISTA?1:2);
  if(i==2) { flFechar(); return; }            // a ilha perguntou onde salvar
  if(!i) flAvisar("Não deu agora. Tente de novo");
  else fl.dip=1;
  flLer();
}
static const char *flRotulo(int acao) {
  static char b[96]; int i=flIndice(); const CatItem *ci=i<0?NULL:cat_item_exato(i);
  switch(acao) {
    case FL_VER: return ci && (ci->progresso>0 || (fl.serie && ci->episodio>0))?"Continuar":fl.serie?"Ver episódios":"Assistir";
    case FL_LISTA: return fl.salvo?"Tirar da minha lista":"Minha lista";
    case FL_NOTA: if(!fl.nota) return "Dar nota"; snprintf(b,sizeof b,"Sua nota: %d,%d",fl.nota/2,fl.nota%2*5); return b;
    case FL_SORTEAR: { int t=flTema(); if(t<0) return fl.daHome?"Sortear um título":"Sortear outro"; snprintf(b,sizeof b,"Sortear em %s",BC_TEMA[t].nome); return b; }
    case FL_CATEGORIAS: return "Categorias";
    case FL_VISTO: return fl.visto?"Desmarcar visto":"Já vi";
    default: return "Menu completo";
  }
}
// As seis posições, em volta do centro; a primeira no alto à esquerda.
static void flPos(int i,float *x,float *y) {
  float a=(i-.5f)*1.0471976f;
  if(i==FL_MAIS) { *x=0; *y=2.62f; return; }
  *x=sinf(a); *y=-cosf(a);
}
static void flAndar(int dx,int dy) {
  float x,y,melhor=1e9f; int vai=-1;
  flPos(fl.foco,&x,&y);
  for(int i=0;i<(fl.daHome?FL_N:FL_MAIS);i++) {
    float a,b,d,cosv;
    if(i==fl.foco) continue;
    flPos(i,&a,&b); a-=x; b-=y; d=sqrtf(a*a+b*b); cosv=(a*dx+b*dy)/d;
    if(cosv<.45f) continue;
    d*=1+(1-cosv)*2.4f;
    if(d<melhor) { melhor=d; vai=i; }
  }
  if(vai>=0) { fl.foco=vai; fl.avisoT=0; }
}

// --- teclas ------------------------------------------------------------------
static int bcTeclaVoltar(SDL_Keycode k) { return k==SDLK_ESCAPE || k==SDLK_AC_BACK || k==SDLK_BACKSPACE || k==SDLK_DELETE; }
static int sobreEvento(const SDL_Event *e) {
  SDL_Keycode k; int ok, desce=e->type==SDL_KEYDOWN;
  if(!bc_sobre_ativo()) return 0;
  if(fl.notando) { if(reacao_aberta()) reacao_evento(e,1); return 1; }
  if(!desce && e->type!=SDL_KEYUP) return 1;
  k=e->key.keysym.sym;
  ok=k==SDLK_RETURN||k==SDLK_KP_ENTER||k==SDLK_SPACE;
  if(so.fase) { if(desce && bcTeclaVoltar(k)) soParar(); return 1; }
  if(ok) {
    int *soltar=fl.aberto?&fl.soltar:&rt.soltar, *aperto=fl.aberto?&fl.ok:&rt.ok;
    if(desce) { if(!e->key.repeat && !*soltar) *aperto=1; return 1; }
    if(*soltar) { *soltar=0; return 1; }
    if(!*aperto) return 1;
    *aperto=0;
    if(fl.aberto) { if(fl.espera<0) { if(fl.disco) diOk(); else flFazer(fl.foco); } } else rtOk();
    return 1;
  }
  if(!desce) return 1;
  if(bcTeclaVoltar(k)) {
    if(fl.aberto) { if(fl.disco && di.sub && fl.espera<0) di.sub=di.nivel=0; else flFechar(); }
    else { if(!rt.aplicado && bc.ativo) rtAplicar(); rt.aberto=0; }
    return 1;
  }
  if(fl.aberto) {
    fl.ok=0;
    if(fl.espera>=0) return 1;
    if(fl.disco) { if(k==SDLK_LEFT||k==SDLK_RIGHT||k==SDLK_UP||k==SDLK_DOWN) diAndar(k==SDLK_LEFT?-1:k==SDLK_RIGHT,k==SDLK_UP?-1:k==SDLK_DOWN); }
    else if(k==SDLK_LEFT) flAndar(-1,0); else if(k==SDLK_RIGHT) flAndar(1,0);
    else if(k==SDLK_UP) flAndar(0,-1); else if(k==SDLK_DOWN) flAndar(0,1);
  } else { rt.ok=0; rtTecla(k); }
  return 1;
}

static float flPasso(float *v,float a,float alvo,float dt,float w) { return anim_mola2_reduzida(v,a,alvo,dt,w,ajustes_animacoes_reduzidas()); }
static void sobreAtualizar(float dt) {
  soAtualizar(dt);
  if(fl.notando) {
    if(reacao_aberta()) fl.notaFim=0;
    else if((fl.notaFim+=dt)>.6f) fl.notando=0;
  }
  if(fl.aberto || fl.anim>0) {
    float x,y;
    fl.anim=flPasso(&fl.vAnim,fl.anim,fl.aberto?1:0,dt,fl.aberto?(fl.disco?10.5f:14):22);
    if(fl.disco) diAtualizar(dt);
    if(!fl.aberto && fl.anim<.01f) fl.anim=fl.vAnim=0;
    flPos(fl.foco,&x,&y);
    fl.x=flPasso(&fl.vx,fl.x,x,dt,22); fl.y=flPasso(&fl.vy,fl.y,y,dt,22);
    for(int i=0;i<FL_N;i++) fl.fa[i]=flSemMov()?fl.foco==i:anim_mola(fl.fa[i],fl.foco==i,dt,fl.foco==i?NV_MOLA_FOCO:NV_MOLA_DESFOCO);
    fl.dip=fmaxf(0,fl.dip-dt*3); fl.avisoT=fmaxf(0,fl.avisoT-dt);
  }
  if(fl.aberto) {
    if(fl.lido!=cat_revisao()) { fl.lido=cat_revisao(); flLer(); }
    if(!fl.id[0]) flPedir();
    if(fl.espera>=0) {
      fl.tempo+=dt;
      if(fl.id[0]) { int a=fl.espera; fl.espera=-1; flFazer(a); }
      else if((fl.pedido && fl.tempo>1 && !desc_titulo_buscando() && fl.tempo>4) || fl.tempo>16) {
        fl.espera=-1; fl.pedido=0; flAvisar("O catálogo não respondeu");
      }
    }
  }
  if(rt.aberto || rt.anim>0) {
    rt.anim=flPasso(&rt.vAnim,rt.anim,rt.aberto?1:0,dt,rt.aberto?11:18);
    if(!rt.aberto && rt.anim<.01f) rt.anim=rt.vAnim=0;
    rt.rol=flPasso(&rt.vRol,rt.rol,(float)rt.alvo,dt,13);
    rt.hub=flSemMov()?rt.nivel:anim_mola(rt.hub,(float)rt.nivel,dt,16);
    if(rt.aberto && bc.ativo && !rt.aplicado && (rt.parado+=dt)>.6f) rtAplicar();
  }
}

// --- desenho -----------------------------------------------------------------
// Uma seta feita de dois traços: não depende de a fonte da TV ter o sinal.
static void flSeta(float x,float y,float s,int lado,float a) {
  float l=s*1.02f, e=s*.24f;
  for(int k=-1;k<=1;k+=2) {
    float my=y+k*s*.36f;
    gfx_girar(k*lado*-.7853982f,x,my);
    gfx_cor((GfxRect){x-l*.5f,my-e*.5f,l,e},.5f,1,1,1,a);
  }
  gfx_sem_girar();
}
static float flTinta[3]={1,1,1};   // o disco pinta os mesmos ícones de escuro
static void flDado(float x,float y,float s,float a) {
  GfxRect r=bcCirculo(x,y,s*.82f);
  gfx_anel(r,.24f,s*.075f,flTinta[0],flTinta[1],flTinta[2],a);
  for(int i=0;i<5;i++) { float dx=i==4?0:(i&1?1:-1)*s*.19f, dy=i==4?0:(i&2?1:-1)*s*.19f; gfx_cor(bcCirculo(x+dx,y+dy,s*.115f),.5f,flTinta[0],flTinta[1],flTinta[2],a); }
}
static void flRodinha(float x,float y,float s,float a) {
  gfx_anel(bcCirculo(x,y,s*.92f),.5f,s*.075f,flTinta[0],flTinta[1],flTinta[2],a);
  for(int i=0;i<4;i++) { gfx_girar(i*.7853982f,x,y); gfx_cor((GfxRect){x-s*.42f,y-s*.032f,s*.84f,s*.064f},.5f,flTinta[0],flTinta[1],flTinta[2],a*.9f); }
  gfx_sem_girar();
}
static void flIcone(int i,float x,float y,float s,float a) {
  const char *n=i==FL_VER?"pl_play-f":i==FL_LISTA?(fl.salvo?"aj_check":"aj_plus"):i==FL_NOTA?(fl.nota?"pl_star-f":"pl_star"):fl.visto?"aj_circle-check":"aj_eye";
  if(i==FL_SORTEAR) { flDado(x,y,s,a); return; }
  if(i==FL_CATEGORIAS) { flRodinha(x,y,s,a); return; }
  gfx_icone(bcCirculo(x,y,s),n,flTinta[0],flTinta[1],flTinta[2],a);
}
static void flToque(int i,int b) { (void)b; if(!fl.aberto || fl.espera>=0) return; if(i<0) { flFechar(); return; } fl.foco=i; flFazer(i); }
static void flPassar(int i,int b) { (void)b; if(fl.aberto && i>=0) fl.foco=i; }
static void flDesenhar(void) {
  float u=bcEscala(), t=anim_clamp(fl.anim,0,1), h=652*u, w=608*u, R=189*u, d=109*u, cx, cy, tx, ty, s;
  float extra=fl.daHome?74*u:0;
  GfxRect p, tela={0,0,NV_TELA_W,NV_TELA_H};
  if(t<=.004f) return;
  gfx_cor(tela,0,.016f,.022f,.042f,.64f*t);
  // Nasce no título e fica por cima dele, sem sair da tela.
  cx=fl.origem.x+fl.origem.w*.5f; cy=fl.origem.y+fl.origem.h*.5f;
  tx=anim_clamp(cx,w*.5f+48*u,NV_TELA_W-w*.5f-48*u);
  ty=anim_clamp(cy,282*u+44*u,NV_TELA_H-(h-282*u)-44*u-extra);
  s=flSemMov()?1:.42f+.58f*t;
  gfx_transformar(tx,ty,s,(cx-tx)*(1-t),(cy-ty)*(1-t));
  p=(GfxRect){tx-w*.5f,ty-282*u,w,h};
  if(fl.aberto) { ponteiro_alvo(0,0,NV_TELA_W,NV_TELA_H,NULL,flToque,-1,0); ponteiro_alvo(p.x,p.y,p.w,p.h,NULL,NULL,0,0); }
  gfx_sombra_sob((GfxRect){p.x-60*u,p.y-30*u,p.w+120*u,p.h+130*u},1,70*u*gfx_escala(),.5f*w/h,0,0,0,.50f*t,p,102*u,0);
  { int vidro=ajustes_vidro() && !bcSimples(); float raio=102*u/h;
    gfx_vidro_camada=1;
    if(vidro) gfx_vidro_material(p,raio,.90f,t);
    gfx_cor(p,raio,.115f,.105f,.150f,(vidro?.62f*bc_vidro_tinta():.98f)*t);
    if(vidro && ajustes_vidro_tipo()!=2) gfx_luz_canto(p,raio,p.w*.3f,0,p.w*.8f,.72f,.80f,1,.13f*t);
    gfx_vidro_camada=0;
    gfx_anel(p,raio,1.6f*u,.86f,.91f,1,(ajustes_vidro_tipo()==1?.60f:.34f)*t);
    if(vidro && ajustes_vidro_iris()==1) bc_iris(p,raio,3*u,.42f,t); }   // a tinta acima cobre o do material
  // As linhas, os botões e o anel que anda entre eles.
  for(int i=0;i<6;i++) {
    float a=(i-.5f)*1.0471976f-1.5707963f;
    gfx_girar(a,tx,ty);
    gfx_cor((GfxRect){tx+74*u,ty-1*u,(R-d*.5f-74*u)*t,2*u},0,1,1,1,.20f*t);
  }
  gfx_sem_girar();
  for(int i=0;i<6;i++) {
    float x,y,f=anim_clamp(fl.fa[i],0,1),k=anim_saida(anim_clamp(t*1.5f-i*.07f,0,1)),dd;
    int liga=(i==FL_LISTA && fl.salvo)||(i==FL_VISTO && fl.visto)||(i==FL_NOTA && fl.nota);
    GfxRect b;
    flPos(i,&x,&y); x=tx+x*R*k; y=ty+y*R*k;
    dd=d*(.55f+.45f*k)*(1+.05f*f-(fl.ok && fl.foco==i?.07f:0)+(fl.foco==i?.10f*fl.dip:0));
    b=bcCirculo(x,y,dd);
    gfx_cor(b,.5f,1,1,1,(.075f+.10f*f+(liga?.10f:0))*k*t);
    gfx_anel(b,.5f,1.6f*u,.88f,.93f,1,(.24f+(liga?.30f:0))*(1-f)*k*t);
    if(fl.espera==i) gfx_arco((GfxRect){b.x-9*u,b.y-9*u,b.w+18*u,b.h+18*u},5*u,fmodf(fl.tempo*.9f,1),.28f,.63f,.89f,1,t);
    else flIcone(i,x,y,45*u*(1+.10f*f),k*t*(.86f+.14f*f));
    if(fl.aberto) ponteiro_alvo(b.x,b.y,b.w,b.h,flPassar,flToque,i,0);
  }
  if(fl.foco<FL_MAIS && fl.espera<0) {
    float dd=d*1.05f+10*u; GfxRect g=bcCirculo(tx+fl.x*R,ty+fl.y*R,dd);
    if(!bc_iris_foco(g,.5f,6*u,t)) gfx_anel(g,.5f,4*u,.93f,.97f,1,.95f*t);
  }
  // O título, no centro.
  { GLuint tex=fl.capa && *fl.capa?tex_obter_larg_qualquer(fl.capa,240):0; float c=148*u*(1+(1-t)*.8f); GfxRect r=bcCirculo(tx,ty,c);
    gfx_cor(r,.5f,.12f,.16f,.24f,t);
    if(tex) { gfx_tex_aspect_atual=tex_aspecto(fl.capa); gfx_rect(r,tex,GFX_AVATAR,0,-1,.10f,0,.30f,.16f,0,t); gfx_tex_aspect_atual=0; }
    gfx_anel_fora(r,.5f,3*u,4*u,.95f,.98f,1,.95f*t); }
  { char sub[288]; float a=anim_clamp(t*2-1,0,1), y=p.y+536*u;
    snprintf(sub,sizeof sub,"%s%s%s",fl.titulo,fl.meta[0]?"  ·  ":"",fl.meta);
    if(txt_largura(TXT_BODY,sub)>w-84*u) snprintf(sub,sizeof sub,"%s",fl.titulo);
    if(fl.avisoT>0 && fl.aviso) bcTexto(TXT_HEADLINE,fl.aviso,tx,y,w-70*u,0,a*anim_clamp(fl.avisoT*4,0,1));
    else bcTexto(TXT_TITULO3,fl.espera>=0?"Um instante":flRotulo(fl.foco),tx,y,w-70*u,0,a);
    bcTexto(TXT_BODY,sub,tx,y+58*u,w-84*u,1,a); }
  if(fl.daHome) {
    float f=anim_clamp(fl.fa[FL_MAIS],0,1); GfxRect b={tx-150*u,p.y+p.h+16*u,300*u,58*u};
    bcPainel(b,.5f,t); gfx_cor(b,.5f,1,1,1,.12f*f*t);
    if(f>.02f && !bc_iris_foco(b,.5f,5*u,f*t)) gfx_anel(b,.5f,3*u,.93f,.97f,1,.95f*f*t);
    bcTexto(TXT_BODY,"Mais opções",tx,b.y+b.h*.5f,260*u,0,t);
    if(fl.aberto) ponteiro_alvo(b.x,b.y,b.w,b.h,flPassar,flToque,FL_MAIS,0);
  }
  gfx_sem_transformar();
}
#include "disco.inc"
static void rtToque(int d,int b) {
  (void)b; if(!rt.aberto) return;
  if(d==99) { rt.nivel=1; rtOk(); } else if(d==98) { rtAplicar(); rt.aberto=0; }
  else if(d==97) rtTipo(1); else if(!d) { rt.nivel=0; rtOk(); } else { rt.nivel=0; rt.alvo+=d; rt.parado=0; rt.aplicado=0; }
}
static void rtDesenhar(void) {
  float u=bcEscala(), t=anim_clamp(rt.anim,0,1), w=NV_TELA_W, h=NV_TELA_H, passo=.314159f;
  float cx=w*.5f, cy=h+176*u+(1-t)*420*u, r1=832*u, r0=480*u, giro=(floorf(rt.rol+.5f)-rt.rol)*passo, a=anim_clamp(t*1.6f,0,1);
  int base=(int)floorf(rt.rol+.5f), tema;
  char s[96];
  GfxRect hub;
  if(t<=.004f || !rt.n) return;
  gfx_cor((GfxRect){0,0,w,h},0,.016f,.022f,.042f,.46f*t);
  if(rt.aberto) ponteiro_alvo(0,0,w,h,NULL,rtToque,98,0);
  bc_roda(cx,cy,r0,r1,passo,giro,40*u,a);
  for(int k=-5;k<=5;k++) {
    int q=base+k, i=rt.lista[((q%rt.n)+rt.n)%rt.n]; const char *nome=i?BC_TEMA[i-1].nome:"Tudo";
    float an=k*passo+giro, f=anim_clamp(1-fabsf(an)/passo,0,1), so_=1-anim_clamp((fabsf(an)-1.2f)/.35f,0,1), rm, x, y;
    if(so_<=.01f) continue;
    f=f*f*(3-2*f);
    rm=(r0+r1)*.5f+(44+20*f)*u; x=cx+sinf(an)*rm; y=cy-cosf(an)*rm;
    if(y>h+30*u) continue;
    gfx_girar(an,x,y);
    { TxtLinha l=txt_linha_corta(TXT_HEADLINE,nome,16,22,38,255,250*u), m=txt_linha_corta(TXT_BODY,nome,240,244,255,255,214*u);
      if(f>.02f) txt_desenhar_alpha(l,x-l.w*.5f,y-l.h*.5f,anim_clamp(f*2-1,0,1)*a);
      if(f<.98f) txt_desenhar_alpha(m,x-m.w*.5f,y-m.h*.5f,anim_clamp(1-f*2,0,1)*so_*a*.94f); }
    gfx_sem_girar();
    if(rt.aberto) ponteiro_alvo(x-110*u,y-120*u,220*u,240*u,NULL,rtToque,k,0);
  }
  // O miolo sorteia; ali, os lados trocam filmes e séries.
  hub=bcCirculo(cx,cy,838*u);
  gfx_cor(hub,.5f,.085f,.110f,.180f,.93f*a);
  gfx_luz_canto(hub,.5f,hub.w*.5f,0,300*u,.55f,.68f,1,(.12f+.16f*rt.hub)*a);
  if(rt.hub<.98f) gfx_anel(hub,.5f,2*u,.86f,.92f,1,.34f*(1-rt.hub)*a);
  if(rt.hub>.02f && !bc_iris_foco(hub,.5f,7*u,rt.hub*a)) gfx_anel(hub,.5f,4*u,.93f,.97f,1,.95f*rt.hub*a);
  tema=rtTema();
  snprintf(s,sizeof s,tema<0?"Sortear um título":"Sortear em %s",tema<0?"":BC_TEMA[tema].nome);
  flDado(cx,cy-362*u,44*u,a*(.75f+.25f*rt.hub));
  bcTexto(TXT_HEADLINE,s,cx,cy-314*u,560*u,0,a);
  // Filmes ou séries: a cápsula fica sempre à vista e acende quando os lados a trocam.
  { float cy2=cy-262*u, lg=txt_largura(TXT_BODY,BC_TIPO[rt.tipo])+132*u; GfxRect p={cx-lg*.5f,cy2-27*u,lg,54*u};
    gfx_cor(p,.5f,1,1,1,(.07f+.13f*rt.hub)*a);
    gfx_anel(p,.5f,1.6f*u,.88f,.93f,1,(.22f+.40f*rt.hub)*a);
    flSeta(p.x+30*u,cy2,15*u,-1,(.55f+.45f*rt.hub)*a); flSeta(p.x+p.w-30*u,cy2,15*u,1,(.55f+.45f*rt.hub)*a);
    bcTexto(TXT_BODY,BC_TIPO[rt.tipo],cx,cy2,lg-110*u,0,a); }
  if(rt.aberto) { ponteiro_alvo(cx-300*u,cy-400*u,600*u,108*u,NULL,rtToque,99,0); ponteiro_alvo(cx-300*u,cy-292*u,600*u,62*u,NULL,rtToque,97,0); }
}
static void soDesenhar(void) {
  float u=bcEscala(), a=anim_clamp(so.t*5,0,1); char s[96]; GfxRect r;
  if(!so.fase) return;
  snprintf(s,sizeof s,bc.tema<0?"Sorteando":"Sorteando em %s",bc.tema<0?"":BC_TEMA[bc.tema].nome);
  r.w=txt_largura(TXT_HEADLINE,s)+130*u; r.h=76*u; r.x=(NV_TELA_W-r.w)*.5f; r.y=NV_TELA_H*.49f+366*u;
  bcPainel(r,.5f,a);
  gfx_girar(so.t*5,r.x+44*u,r.y+r.h*.5f); flDado(r.x+44*u,r.y+r.h*.5f,34*u,a); gfx_sem_girar();
  bcTexto(TXT_HEADLINE,s,r.x+r.w*.5f+22*u,r.y+r.h*.5f,r.w,0,a);
}
static void sobreDesenhar(void) { soDesenhar(); if(fl.disco) diDesenhar(); else flDesenhar(); rtDesenhar(); }
