// Mosaico • visão local das fileiras já publicadas pela Home.
// Não retém ponteiros do catálogo. A mesma semente ordena novas publicações
// enquanto o usuário navega. Reentrar pelo menu sorteia uma nova sequência.
typedef struct { unsigned ordem; int indice; } BcFilme;
static struct {
  int ativo, pronto, n, pos, linha, ok;
  unsigned cat, fil, rev, semente;
  uint64_t sessao;
  float deslize, subida, tamanho, tempo, toque, pausa, faixa;
  char id[sizeof(((CatItem *)0)->imdb)];
  BcFilme lista[MAX_FIL * MAX_CARDS];
} bc;
static unsigned bcSorteio;
static unsigned bcMistura(unsigned x) {
  x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu;
  return x ^ (x >> 16);
}
static int bcOrdem(const void *a, const void *b) {
  const BcFilme *x=a,*y=b;
  if (x->ordem==y->ordem) return (x->indice>y->indice)-(x->indice<y->indice);
  return (x->ordem>y->ordem)-(x->ordem<y->ordem);
}
void bc_mosaico(int ativo) {
  if (!!ativo == bc.ativo) return;
  memset(&bc,0,sizeof bc);
  bc.ativo=!!ativo;
  bc.linha=0;
  bc.sessao=perfis_sessao_geracao();
  bc.semente=bcMistura(SDL_GetTicks()+(++bcSorteio)*2654435761u);
  temAncoraFoco=temItemFoco=temCartaoFoco=0;
}
int bc_mosaico_ativo(void) { return bc.ativo; }
static int bcMod(int x) { return bc.n ? ((x%bc.n)+bc.n)%bc.n : 0; }
static int bcLinhas(void) { return bc.n>=15?5:bc.n>=9?3:1; }
// A janela mostra a vizinhança imediata, mesmo quando a última fileira
// só tem poucos títulos. A segunda volta usa cenas, e não uma cópia da capa.
static float bcEscala(void);
static int bcPasso(void) {
  int passo=(int)roundf(NV_TELA_W/(274*bcEscala()));
  if(passo<3) passo=3;
  if(passo>15) passo=15;
  if(bc.n>=9 && bc.n<3*passo) passo=bc.n/3;
  return passo;
}
static int bcPos(int linha,int col) {
  return bcMod(bc.pos+linha*bcPasso()+col);
}
static const CatItem *bcItem(int pos) {
  return pos>=0 && pos<bc.n ? cat_item_exato(bc.lista[pos].indice) : NULL;
}
static void bcMemoria(void) {
  const CatItem *ci=bcItem(bc.pos);
  snprintf(bc.id,sizeof bc.id,"%s",ci?ci->imdb:"");
}
static void bcSincronizar(void) {
  static int tabela[16384], obras[16384];
  _Static_assert(MAX_FIL*MAX_CARDS < 16384,"ajustar tabela do mosaico");
  if (!bc.ativo) return;
  if (bc.sessao!=perfis_sessao_geracao()) { bc_mosaico(0); return; }
  if (bc.pronto && bc.cat==cat_revisao() && bc.fil==fil_revisao() && bc.rev==bcFileirasRev) return;
  bc.cat=cat_revisao(); bc.fil=fil_revisao(); bc.rev=bcFileirasRev;
  bc.n=0; bc.pronto=1; bc.ok=0; bc.pos=0;
  memset(tabela,0,sizeof tabela); memset(obras,0,sizeof obras);
  for (int r=0;r<nFileiras && r<MAX_FIL;r++) {
    const Fileira *f=&fileiras[r];
    if (f->tipo==FILEIRA_SOCIAL || f->tipo==FILEIRA_CATALOGOS) continue;
    int n=f->stackN?f->stackN:f->n;
    for(int c=0;c<n && c<MAX_CARDS;c++) {
      int idx=fileiraItemIndice(f,c);
      const CatItem *ci=idx<0?NULL:cat_item_exato(idx);
      if(!ci || !ci->imdb[0] || !ci->titulo[0] || strcmp(ci->tipo,"movie") || filmeVistoOculto(ci)) continue;
      unsigned h=2166136261u;
      for(const unsigned char *p=(const unsigned char*)ci->imdb;*p;p++) h=(h^*p)*16777619u;
      unsigned k=h&16383u;
      while(tabela[k]) {
        const CatItem *outro=bcItem(tabela[k]-1);
        if(outro && !strcmp(outro->imdb,ci->imdb)) break;
        k=(k+1)&16383u;
      }
      if(tabela[k]) continue;
      // O mesmo filme pode ter IDs diferentes em dois provedores.
      if(ci->tmdb>0) {
        unsigned j=bcMistura((unsigned)ci->tmdb)&16383u;
        while(obras[j] && bcItem(obras[j]-1)->tmdb!=ci->tmdb) j=(j+1)&16383u;
        if(obras[j]) continue;
        obras[j]=bc.n+1;
      }
      bc.lista[bc.n]=(BcFilme){bcMistura(h^bc.semente),idx};
      tabela[k]=++bc.n;
    }
  }
  qsort(bc.lista,bc.n,sizeof bc.lista[0],bcOrdem);
  bc.linha%=bcLinhas();
  for(int i=0;i<bc.n && bc.id[0];i++) {
    const CatItem *ci=bcItem(i);
    if(ci && !strcmp(ci->imdb,bc.id)) {bc.pos=i; break;}
  }
  bcMemoria();
}
static float bcEscala(void) { return fminf(NV_TELA_H/1080.f,NV_TELA_W/1060.f); }
static float bcY(int linha) {
  return NV_TELA_H*.49f+(linha+bc.subida)*245*bcEscala();
}
static GfxRect bcCirculo(float x,float y,float d) { return (GfxRect){x-d*.5f,y-d*.5f,d,d}; }
static void bcPublicar(GfxRect r,int abrir) {
  const CatItem *ci=bcItem(bc.pos);
  if(!ci || strcmp(bc.id,ci->imdb) || bc.cat!=cat_revisao() || bc.sessao!=perfis_sessao_geracao()) return;
  itemFoco.indice=bc.lista[bc.pos].indice;
  itemFoco.rect=r; itemFoco.arte=arte_por_formato(ci,0);
  itemFoco.titulo=ci->titulo; itemFoco.genero=ci->genero; itemFoco.meta=ci->meta;
  publicarItemFoco(); ancoraFoco=r; temAncoraFoco=1; temCartaoFoco=0;
  if(abrir) pedidoAbrir=1;
}
static void bcConfirmar(void) {
  if(bc.n) bcPublicar(bcCirculo(NV_TELA_W*.5f,bcY(0),266*bcEscala()),1);
}
static void bcMover(int linha,int col) {
  if(!bc.n) return;
  int novo=bcPos(linha,col);
  if(novo==bc.pos) return;
  int l=(bc.linha+linha+bcLinhas())%bcLinhas();
  float passo=col+((l&1)-(bc.linha&1))*.5f;
  bc.pausa=1.1f;
  bc.subida=anim_clamp(bc.subida+linha,-1,1);
  bc.deslize=anim_clamp(bc.deslize+passo,-1,1);
  bc.pos=novo; bc.linha=l; bc.ok=0; bc.tamanho=0;
  if(ajustes_animacoes_reduzidas()) {bc.subida=bc.deslize=0; bc.tamanho=1;}
  bcMemoria();
}
static void bcToque(int pos,int linha) {
  if (!bc.ativo || bc.cat!=cat_revisao() || pos<0 || pos>=bc.n || bc.rev!=bcFileirasRev) return;
  bc.pos=pos; bc.linha=(bc.linha+linha+bcLinhas())%bcLinhas(); bc.subida=bc.deslize=0;
  bcMemoria(); bcConfirmar();
}
static void bcEvento(const SDL_Event *e) {
  if(e->type!=SDL_KEYDOWN && e->type!=SDL_KEYUP) return;
  bcSincronizar();
  if(!bc.ativo) return;
  SDL_Keycode k=e->key.keysym.sym;
  int ok=k==SDLK_RETURN||k==SDLK_KP_ENTER||k==SDLK_SPACE;
  if(e->type==SDL_KEYUP) {
    if(ok && bc.ok) { bc.ok=0; bcConfirmar(); }
    return;
  }
  if(ok) {if(!e->key.repeat) bc.ok=1; return;}
  bc.ok=0;
  if(k==SDLK_ESCAPE || k==SDLK_AC_BACK || k==SDLK_BACKSPACE || k==SDLK_DELETE) {
    bc_mosaico(0); return;
  }
  if(k==SDLK_UP && (bc.n<9 || !bc.linha)) {pedidoMenu=1;return;}
  if(k==SDLK_UP || k==SDLK_DOWN) {
    if(bc.n>=9) bcMover(k==SDLK_UP?-1:1,0);
  } else if(k==SDLK_LEFT || k==SDLK_RIGHT) bcMover(0,k==SDLK_LEFT?-1:1);
}
static void bcAtualizar(float dt) {
  bcSincronizar();
  bc.pausa=fmaxf(0,bc.pausa-dt);
  if(!ajustes_animacoes_reduzidas() && !gfx_efeitos_minimos() && !bc.pausa && bc.n>1) {
    bc.tempo=fmodf(bc.tempo+dt,62.831853f);
    bc.faixa=fmodf(bc.faixa+fminf(dt,.05f)*.052f,bc.n);
  }
  bc.subida=anim_mola(bc.subida,0,dt,21);
  bc.deslize=anim_mola(bc.deslize,0,dt,21);
  bc.tamanho=anim_mola(bc.tamanho,1,dt,18);
}
static void bcTexto(int fonte,const char *texto,float x,float y,float largura,int secundario) {
  TxtLinha t=txt_linha_corta(fonte,texto,secundario?191:248,secundario?205:249,secundario?226:255,255,largura);
  txt_desenhar(t,x-t.w*.5f,y-t.h*.5f);
}
static void bcBolha(int l,int col) {
  int sel=!l && !col;
  float fluxo=abs(l)==2?(l<0?-bc.faixa:bc.faixa):0;
  int passo=(int)floorf(fluxo);
  int pos=bcPos(l,col-passo);
  int ordem=l*bcPasso()+col;
  int cena=ordem<-(bc.n/2) || ordem>=(bc.n+1)/2;
  if(bc.n<9 && cena) return;
  const CatItem *ci=bcItem(pos);
  if(!ci) return;
  float u=bcEscala(), y=bcY(l);
  float dx=(col+(fluxo-passo)+(abs(l)%2 ? (bc.linha&1?-.5f:.5f):0)+bc.deslize)*274*u;
  if(!sel && bc.tempo>0 && !ajustes_animacoes_reduzidas()) {
    dx+=u*8*sinf(.7f*bc.tempo+l*1.5f);
    y+=u*5*sinf(.9f*bc.tempo+.7f*col+l);
  }
  float x=NV_TELA_W*.5f+dx;
  float borda=anim_clamp(fabsf(dx)/(NV_TELA_W*.5f),0,1);
  float d=(sel?221+45*bc.tamanho:232-10*borda*borda)*u;
  GfxRect r=bcCirculo(x,y,d);
  if(r.x+r.w<0 || r.x>NV_TELA_W || r.y+r.h<0 || r.y>NV_TELA_H) return;
  const char *arte=cena && ci->backdrop[0]?ci->backdrop:arte_por_formato(ci,0);
  if(!arte||!*arte) arte=ci->backdrop;
  GLuint tex=arte && *arte?tex_obter_larg_qualquer(arte,cena?384:320):0;
  if(sel) {
    bcPublicar(r,0);
    if(!gfx_efeitos_minimos()) {
      GfxRect halo=bcCirculo(x,y,440*u);
      gfx_luz_canto(halo,0,220*u,220*u,220*u,.59f,.79f,1,.39f);
    }
  }
  gfx_cor(r,.5f,.12f,.16f,.24f,1);
  if(tex) {
    gfx_tex_aspect_atual=tex_aspecto(arte);
    gfx_rect(r,tex,GFX_AVATAR,0,0,.10f,0,1,1,1,sel?1:.96f-.19f*borda*borda-.085f*abs(l)-(cena?.08f:0));
    gfx_tex_aspect_atual=0;
  } else bcTexto(TXT_CAPTION,ci->titulo,x,y,d*.86f,0);
  if(!gfx_efeitos_minimos()) {
    gfx_luz_canto(r,.5f,d*.26f,0,d*.73f,.90f,.95f,1,sel?.18f:.105f);
    gfx_anel(r,.5f,1.8f*u,.92f,.95f,1,sel?.72f:.31f);
  }
  if(sel) {
    gfx_anel_fora(r,.5f,2*u,8*u,.035f,.065f,.12f,1);
    gfx_anel_fora(r,.5f,5*u,5*u,.91f,.97f,1,1);
  }
  ponteiro_alvo(r.x,r.y,r.w,r.h,NULL,bcToque,pos,l);
}
#ifdef NV_TOUCH_UI
static int bcArrastar(const PonteiroRolagem *e) {
  if(!bc.ativo || bc.n<2) return 0;
  if(e->fase==PONT_ROL_INICIO) {bc.toque=0; return !e->eixoY || bc.n>=9;}
  if(e->fase==PONT_ROL_MOVER || e->fase==PONT_ROL_INERCIA) {
    bc.toque+=e->delta;
    float passo=150*bcEscala();
    if(fabsf(bc.toque)>=passo) {
      int mov=bc.toque>0?-1:1;
      bc.toque=fmodf(bc.toque,passo);
      bcMover(e->eixoY?mov:0,e->eixoY?0:mov);
    }
  }
  return 1;
}
#endif
static void bcDesenhar(void) {
  bcSincronizar();
  float w=NV_TELA_W,h=NV_TELA_H,u=bcEscala();
  GfxRect tela={0,0,w,h};
  gfx_cor(tela,0,.028f,.041f,.081f,1);
  if(!gfx_efeitos_minimos()) {
    gfx_luz_canto(tela,0,w*.23f,h*.27f,w*.65f,.27f,.33f,.59f,.48f);
    gfx_luz_canto(tela,0,w*.87f,h*.48f,w*.59f,.47f,.29f,.38f,.35f);
  }
  const CatItem *ci=bcItem(bc.pos);
  if(!ci) {
    bcTexto(TXT_TITULO3,"Nenhum filme disponível",w*.5f,h*.46f,.90f*w,0);
    bcTexto(TXT_BODY,"Voltar para o início",w*.5f,h*.56f,.85f*w,1);
    return;
  }
#ifdef NV_TOUCH_UI
  ponteiro_rolagem(bcArrastar);
#endif
  int m=bcLinhas();
  for(int l=-m/2;l<=m/2;l++) {
    for(int c=-8;c<=8;c++)
      if(c||l) bcBolha(l,c);
  }
  bcBolha(0,0);
  char info[512];
  snprintf(info,sizeof info,"%s%s%s",ci->meta,ci->meta[0] && ci->genero[0]?"   ·   ":"",ci->genero);
  float medida=fmaxf(txt_largura(TXT_TITULO3,ci->titulo),txt_largura(TXT_BODY,info));
  float largura=fminf(w*.9f,anim_clamp(medida+124*u,610*u,1020*u)), alt=fmaxf(130*u,112);
  float cy=fminf(h-alt*.5f-42*u,h*.49f+404*u);
  GfxRect base={(w-largura)/2,cy-alt/2,largura,alt};
  int vidro=ajustes_vidro() && !gfx_efeitos_minimos();
  if(vidro) gfx_vidro_material(base,.36f,.90f,1);
  gfx_cor(base,.36f,.058f,.081f,.145f,vidro?.61f:.97f);
  if(vidro) gfx_luz_canto(base,.36f,largura*.25f,0,largura*.66f,.65f,.77f,.97f,.21f);
  gfx_anel(base,.36f,1.7f,.84f,.9f,1,.41f);
  bcTexto(TXT_TITULO3,ci->titulo,w*.5f,cy-alt*.15f,largura-86*u,0);
  bcTexto(TXT_BODY,info[0]?info:"Filme",w*.5f,cy+alt*.21f,largura-96*u,1);
  if(w>1550*u && h>=800) {
    for(int lado=-1;lado<=1;lado+=2) {
      float cx=w*.5f+lado*(w*.5f-234*u);
      GfxRect tecla={cx-146*u,cy-32*u,292*u,64*u};
      if(vidro) gfx_vidro_material(tecla,.5f,.85f,1);
      gfx_cor(tecla,.5f,.044f,.064f,.115f,vidro?.57f:.93f);
      gfx_anel(tecla,.5f,1.4f,.82f,.89f,1,.32f);
      bcTexto(TXT_BODY,lado<0?"OK   Ver detalhes":"Voltar   Início",cx,cy,252*u,0);
    }
  }
}
