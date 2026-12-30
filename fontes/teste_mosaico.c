#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <assert.h>

#include <math.h>
#include <stdint.h>
#define MAX_FIL 248
#define MAX_CARDS 41
#define NV_TELA_W 1920.f
#define NV_TELA_H 1080.f
typedef struct {float x,y,w,h;} GfxRect;
typedef struct { char imdb[64],tipo[12],titulo[128],genero[128],meta[128],backdrop[64]; long tmdb; float progresso; int episodio; } CatItem;
typedef struct {char title[128],base[600],type[8],catId[96],genre[96],addonId[96],prov[8],tmdbTipo[16];long tmdbId;char midia[8],ordenar[48],ordem[8];long traktLista;char filtros[1024];} ColSource;
typedef struct {int tipo,n,stackN,ini;} Fileira;
typedef struct {int indice; GfxRect rect; const char *titulo,*arte,*genero,*meta;} Item;
typedef int SDL_Keycode;
typedef struct {int type;struct {struct {int sym;} keysym;int repeat;} key;} SDL_Event;
typedef unsigned GLuint;
enum {FILEIRA_SOCIAL=8,FILEIRA_CATALOGOS,SDL_KEYDOWN,SDL_KEYUP,SDLK_ESCAPE,SDLK_DELETE,SDLK_AC_BACK,SDLK_BACKSPACE,SDLK_LEFT,SDLK_RIGHT,SDLK_UP,SDLK_DOWN,SDLK_RETURN,SDLK_KP_ENTER,SDLK_SPACE,SDLK_MENU,SDLK_APPLICATION,TXT_BODY,TXT_HEADLINE,TXT_TITULO3,TXT_CAPTION,GFX_AVATAR,GFX_SNAP};
static int nFileiras,temItemFoco,temAncoraFoco,temCartaoFoco,pedidoAbrir,pedidoMenu,reduz;
static uint64_t sessao=0x100000002ULL;
static unsigned bcFileirasRev,rev;
static GfxRect ancoraFoco;
static Fileira fileiras[MAX_FIL];
static CatItem dados[MAX_FIL*MAX_CARDS];
static Item itemFoco;
typedef unsigned Uint32;
static Uint32 relogio=456; static int pedidoTocar,menuAberto,segurar,toqueLongo;
#define SDL_GetTicks() relogio
#define NV_HOLD_MS 500
#define ponteiro_ok_longo() toqueLongo
#define segurar_venceu(agora,desde,quem) ((agora)-(desde)>=NV_HOLD_MS)
int menu_aberto(void) {return menuAberto;}
int ajustes_ok_segurar(void) {return segurar;}
#define perfis_sessao_geracao() sessao
#define cat_revisao() rev
#define fil_revisao() 0
#define cat_item_exato(i) (dados+(i))
#define fileiraItemIndice(f,c) ((f)->ini+(c))
#define filmeVistoOculto(ci) (!strcmp((ci)->titulo,"visto"))
#define ajustes_animacoes_reduzidas() reduz
#define gfx_efeitos_minimos() 0
#define ajustes_vidro() 1
#define publicarItemFoco() (temItemFoco=1)
#define arte_por_formato(ci,t) ((ci)->backdrop)
#define anim_clamp(x,a,b) fminf(fmaxf(x,a),b)
#define anim_mola(x,y,d,k) (y)
#define anim_mola2(v,x,y,d,k) (y)
#define anim_suave(x) (x)
typedef struct {int w,h;} TxtLinha;
#define txt_linha_corta(...) ((TxtLinha){0,0})
#define txt_desenhar_alpha(...)
#define txt_largura(f,s) (strlen(s)*15)
#define gfx_cor(...)
#define gfx_luz_canto(...)
#define gfx_anel(...)
#define gfx_anel_fora(...)
#define gfx_vidro_material(...)
#define gfx_rect(...)
#define tex_obter_larg_qualquer(...) 0
#define tex_aspecto(...) 0
static float gfx_tex_aspect_atual;
#define gfx_arco(...)
#define gfx_recorte(...)
#define gfx_sem_recorte()
#define gfx_vidro_fundo_passo(...)
#define tex_pedido_fora(...)
typedef struct {int fbo,tex,w,h;} GfxMini;
#define gfx_mini_alvo(...) 0
#define gfx_mini_comecar(...)
#define gfx_mini_terminar()
#define gfx_mini_liberar(m)
static int desfoque;
void negcache_nota(const char *u,int c,int h,long a) {assert(u&&!c&&h==200&&a>0);}
int ajustes_mosaico_desfoque(void) {return desfoque;}
void ajustes_definir_mosaico_desfoque(int l) {desfoque=l;}
#define dados_caminho(c,t,n) snprintf(c,t,"%s.teste",n)
#define gfx_desfocado(...) 0
static int cat_indice_por_imdb(const char *id) {
  for(int i=0;i<MAX_FIL*MAX_CARDS;i++) if(!strcmp(dados[i].imdb,id)) return i;
  return -1;
}
// TMDB de mentira: paginas de vinte, com repetidos de proposito entre as listas.
static int redeTv,redeFilme,fora; static const char *quer; static int rede,redeErro,redePag,redeN,pedidos,fichas; static long ficha; static const char *fichaTipo; static CatItem folha[20];
static void desc_vertudo_fonte_desde(const ColSource *s,int pag) {
  int tv=!strcmp(s->midia,"TV");
  assert(!strcmp(s->prov,"tmdb") && (tv || !strcmp(s->midia,"MOVIE")) && pag>=1 && pag<=500);
  assert(s->filtros[0]=='{' && s->filtros[strlen(s->filtros)-1]=='}' && !strstr(s->filtros,"{,") && !strstr(s->filtros,",,"));
  if(tv) redeTv++; else redeFilme++;
  if(quer && !strstr(s->filtros,quer)) fora++;
  pedidos++; redePag=pag; redeN=rede&&!redeErro&&pag<=4?20:0;
  unsigned h=2166136261u; for(const char *p=s->filtros;*p&&strncmp(p,"\"bc\"",4);p++) h=(h^(unsigned)*p)*16777619u;
  for(int i=0;i<redeN;i++) {
    long id=100000+(i<3?i:(h%30000)*80+pag*20+i);
    CatItem c={{0}}; sprintf(c.imdb,"tmdb:%ld",id); sprintf(c.titulo,"Rede %ld",id);
    strcpy(c.tipo,tv?"series":"movie"); strcpy(c.meta,"1999"); strcpy(c.backdrop,"x"); c.tmdb=id; folha[i]=c;
  }
}
#define desc_vertudo_carregando() 0
#define desc_vertudo_erro() redeErro
#define desc_vertudo_fim() (redePag>=4)
#define desc_vertudo_n() redeN
static int desc_vertudo_item(int i,CatItem *d){*d=folha[i];return i<redeN;}
static int buscando;
#define desc_titulo_buscando() buscando
static void desc_pedir_titulo_semente(const char *i,long t,const char *k,const char *n,const char *a,const char *p){(void)i;(void)a;(void)p;assert((!strcmp(k,"movie")||!strcmp(k,"series"))&&*n);fichaTipo=k;ficha=t;fichas++;}
static int naTela[MAX_FIL*MAX_CARDS+40000],quadro;
#define ponteiro_alvo(x,y,w,h,fn,t,c,l) do { if((void*)t!=(void*)bcToque) break; int q=bcQual(bcTrilha(l),c); assert(q>=0 && q<bc.n && naTela[q]!=quadro); naTela[q]=quadro; } while(0)
#include "mosaico.inc"
// O que o menu flutuante usa do resto do app.
#define NV_MOLA_FOCO 1
#define NV_MOLA_DESFOCO 1
#define anim_saida(x) (x)
#define anim_mola2_reduzida(v,x,y,d,k,r) (y)
#define gfx_transformar(...)
#define gfx_sem_transformar()
#define gfx_girar(...)
#define gfx_sem_girar()
#define gfx_icone(...)
#define gfx_sombra_sob(...)
#define gfx_escala() 1
static int gfx_vidro_camada, salvo, classico, feito, notaAberta;
void bc_iris(GfxRect r,float a,float b,float c,float d) {(void)r;(void)a;(void)b;(void)c;(void)d;}
int  ajustes_vidro_iris(void) {return 1;}
int  bc_iris_foco(GfxRect r,float a,float b,float c) {(void)r;(void)a;(void)b;(void)c;return 0;}
void bc_roda(float a,float b,float c,float d,float e,float f,float g,float h) {(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;}
float bc_vidro_tinta(void) {return 1;}
int  ajustes_vidro_tipo(void) {return 0;}
int  bc_ctx_estado(int i,int *s,int *v) {(void)i;*s=salvo;*v=0;return 1;}
int  bc_ctx_fazer(int i,int q) {feito=i; if(q==1) salvo=!salvo; return 1;}
int  reacao_aberta(void) {return notaAberta;}
int  reacao_evento(const SDL_Event *e,int c) {(void)e;(void)c;return 1;}
int  reacao_detalhe_abrir(const CatItem *ci) {notaAberta=ci!=NULL;return notaAberta;}
void reacao_detalhe_dica(const CatItem *ci,float a) {(void)ci;(void)a;}
int  reacao_nota(const char *id) {(void)id;return 0;}
static void bcMenuClassico(void) {classico++;}
#define txt_desenhar_tom(...) ((void)0)
#define anim_mistura(a,b,t) ((a)+((b)-(a))*(t))
int  bc_gomo_vale(void) {return 1;}
void bc_fundo_ler(GfxRect r) {(void)r;}
float ajustes_vidro_opacidade(void) {return .78f;}
void bc_bolha(GfxRect r,const float *c,float a) {(void)r;(void)c;(void)a;}
void bc_gomo(float a,float b,float c,float d,float e,float f,float g,const float *h,float i,float j) {(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;(void)i;(void)j;}
#include "flutuante.inc"
static void key(int type,int sym) {SDL_Event e={type,{{sym},0}};if(!sobreEvento(&e)) bcEvento(&e);}
static void draw(void){quadro++;relogio+=16;if(bc.ativo)bcAtualizar(.016f);sobreAtualizar(.016f);if(bc.ativo)bcDesenhar();sobreDesenhar();}
static void toque(int sym){key(SDL_KEYDOWN,sym);key(SDL_KEYUP,sym);}
static void segura(void){key(SDL_KEYDOWN,SDLK_RETURN);for(int i=0;i<40;i++)draw();key(SDL_KEYUP,SDLK_RETURN);}
static void filas(int n){nFileiras=1+n/41;for(int i=0;i<nFileiras;i++)fileiras[i]=(Fileira){0,i==nFileiras-1?n%41:41,0,i*41};}
int main(void) {
 for(int i=0;i<MAX_FIL*MAX_CARDS;i++) {
  sprintf(dados[i].imdb,"tt%d",i); sprintf(dados[i].titulo,"Teste %d",i);
  strcpy(dados[i].tipo,"movie");strcpy(dados[i].backdrop,"y");dados[i].tmdb=i+1;
 }
 // Sem rede: tudo o que a Home tem aparece, sem repetir e sem travar.
 redeErro=1;
 for(int n=0;n<=120;n++){
  bc_mosaico(0);filas(n);bc_mosaico(1);
  for(int i=0;i<700;i++) draw();
  assert(bc.n==n);
  pedidoAbrir=pedidoMenu=0;
  key(SDL_KEYUP,SDLK_RETURN);assert(!pedidoAbrir);
  // Tela cheia: cima e baixo sempre andam no mural, nunca abrem nada.
  key(SDL_KEYDOWN,SDLK_UP);key(SDL_KEYDOWN,SDLK_DOWN);assert(!pedidoMenu);
  if(n){
    char id[64]; assert(bcAtual());
    for(int i=0;i<40;i++){key(SDL_KEYDOWN,SDLK_RIGHT);draw();assert(bcAtual());}
    for(int i=0;i<80;i++){key(SDL_KEYDOWN,SDLK_LEFT);draw();assert(bcAtual());}
    for(int i=0;i<8;i++){key(SDL_KEYDOWN,SDLK_DOWN);draw();assert(bcAtual());}
    strcpy(id,bcAtual()->id); rev++;draw();assert(!strcmp(id,bcAtual()->id) && bc.n==n);
    key(SDL_KEYDOWN,SDLK_RETURN);key(SDL_KEYUP,SDLK_RETURN);assert(pedidoAbrir&&temItemFoco);
    assert(!strcmp(dados[itemFoco.indice].imdb,id));
    reduz=1; key(SDL_KEYDOWN,SDLK_RIGHT);assert(!bc.deslize&&!bc.subida);reduz=0;
  }
  // Voltar pede o menu do app e o mural continua ali embaixo.
  pedidoMenu=0;key(SDL_KEYDOWN,SDLK_AC_BACK);assert(bc.ativo && pedidoMenu);pedidoMenu=0;
  bc_mosaico(0);assert(!bc.ativo && !bcLista);
 }
 // Com rede: centenas de passos para cada lado, sempre um filme novo.
 redeErro=0;rede=1;filas(100);bc_mosaico(1);
 for(int i=0;i<60;i++) draw();
 for(int lado=0;lado<2;lado++) {
  static char visto[60000]; char *z=visto; int antes=bc.n;
  int novos=0; if(!lado) memset(z,0,sizeof visto);
  for(int i=0;i<700;i++) {
    int q; key(SDL_KEYDOWN,lado?SDLK_LEFT:SDLK_RIGHT);draw();draw();
    q=bcQual(bc.linha,bc.col); assert(q>=0);
    if(!lado || bc.col<0) { assert(!z[q]); z[q]=1; novos++; }
  }
  if(!lado) { assert(novos==700 && bc.n>antes+3000); for(int i=0;i<700;i++) key(SDL_KEYDOWN,SDLK_LEFT); assert(!bc.col); }
  else assert(novos==700);
 }
 for(int i=0;i<bc.n;i++) for(int j=i+1;j<bc.n;j++) assert(strcmp(bcLista[i].id,bcLista[j].id) || bcLista[i].serie!=bcLista[j].serie);
 // Título novo cresce no fim: o foco e os vizinhos continuam onde estavam.
 { char a[64],b[64]; strcpy(a,bcAtual()->id); strcpy(b,bcFilme(bc.linha,bc.col+1)->id);
   filas(200);rev++;draw(); assert(!strcmp(a,bcAtual()->id) && !strcmp(b,bcFilme(bc.linha,bc.col+1)->id)); }
 // OK num filme de fora do catálogo pede a ficha dele, e não abre outro.
 while(strncmp(bcAtual()->id,"tmdb:",5)) {key(SDL_KEYDOWN,SDLK_LEFT);draw();}
 pedidoAbrir=0; { long t=bcAtual()->tmdb; key(SDL_KEYDOWN,SDLK_RETURN);key(SDL_KEYUP,SDLK_RETURN);
 assert(!pedidoAbrir && !temItemFoco && fichas==1 && ficha==t && !strcmp(fichaTipo,bcAtual()->serie?"series":"movie")); }
 assert(redeTv && redeFilme);
 // Cada categoria, em cada tipo, só traz o que é dela.
 for(int tipo=0;tipo<3;tipo++) for(int t=0;t<BC_NTEMA;t++) {
  if(!bcTemaVale(t,tipo)) continue;
  bcFiltrar(-1,tipo); bcFiltrar(t,tipo); assert(bc.tema==t && !bc.n);
  const char *g=tipo==2?BC_TEMA[t].serie:BC_TEMA[t].filme;
  redeTv=redeFilme=fora=0; quer=tipo?g:NULL;
  for(int i=0;i<200;i++) { draw(); if(!(i%9)) key(SDL_KEYDOWN,SDLK_RIGHT); }
  assert(bc.n>40 && !fora && (tipo!=1||!redeTv) && (tipo!=2||!redeFilme));
  for(int i=0;i<bc.n;i++) assert(!strcmp(bcLista[i].genero,BC_TEMA[t].nome) && (!tipo||bcLista[i].serie==tipo-1));
 }
 quer=NULL;
 // Só Novelas existe em séries: trocar para filmes volta para Tudo.
 for(int t=0;t<BC_NTEMA;t++) if(!BC_TEMA[t].filme) { bcFiltrar(t,2); bcFiltrar(t,1); assert(bc.tema==-1); }
 // Segurar OK abre o menu do título; o soltar desse mesmo OK não escolhe nada.
 bcFiltrar(-1,0); for(int i=0;i<200;i++) draw();
 pedidoAbrir=pedidoTocar=0; { char alvo[160]; strcpy(alvo,bcAtual()->titulo);
 segura(); assert(fl.aberto && !strcmp(fl.titulo,alvo) && fl.foco==FL_VER && !pedidoAbrir && !pedidoTocar); }
 // As setas dão a volta no hexágono e param na borda dele.
 key(SDL_KEYDOWN,SDLK_LEFT);assert(fl.foco==FL_VISTO); key(SDL_KEYDOWN,SDLK_LEFT);assert(fl.foco==FL_VISTO);
 key(SDL_KEYDOWN,SDLK_DOWN);assert(fl.foco==FL_CATEGORIAS); key(SDL_KEYDOWN,SDLK_RIGHT);assert(fl.foco==FL_SORTEAR);
 key(SDL_KEYDOWN,SDLK_UP);assert(fl.foco==FL_NOTA); key(SDL_KEYDOWN,SDLK_UP);assert(fl.foco==FL_LISTA);
 key(SDL_KEYDOWN,SDLK_LEFT);assert(fl.foco==FL_VER);
 toque(SDLK_AC_BACK);assert(!fl.aberto && bc.ativo && !pedidoMenu);
 // Título de fora do catálogo: a ação espera a ficha, que não abre página nenhuma.
 while(strncmp(bcAtual()->id,"tmdb:",5)) {key(SDL_KEYDOWN,SDLK_LEFT);draw();}
 fl.pedido=0; fichas=0; segura(); assert(fl.aberto && fichas==1 && !fl.id[0]);
 key(SDL_KEYDOWN,SDLK_RIGHT);assert(fl.foco==FL_LISTA);toque(SDLK_RETURN);assert(fl.espera==FL_LISTA && !salvo);
 { CatItem *novo=dados+9000; CatItem antes=*novo; novo->tmdb=fl.tmdb; assert(bc_titulo_chegou(9000)==1);
   draw(); assert(fl.espera<0 && salvo && feito==9000 && fl.aberto); *novo=antes; }
 assert(!bc_titulo_chegou(1));             // pedido de outra tela segue o caminho dele
 // Assistir pede para tocar o título do menu; quem espera demais é avisado.
 key(SDL_KEYDOWN,SDLK_LEFT);toque(SDLK_RETURN);draw();assert(pedidoTocar && !fl.aberto && itemFoco.indice==9000);pedidoTocar=0;
 key(SDL_KEYDOWN,SDLK_RIGHT);draw();while(strncmp(bcAtual()->id,"tmdb:",5)) {key(SDL_KEYDOWN,SDLK_RIGHT);draw();}
 segura();toque(SDLK_RETURN);for(int i=0;i<1100;i++)draw();assert(fl.aberto && fl.espera<0 && fl.aviso);toque(SDLK_AC_BACK);
 // A roleta: gira, dá a volta, troca a categoria atrás dela e respeita o tipo.
 segurar=1;segura();assert(rt.aberto && !fl.aberto && rtTema()==-1);
 key(SDL_KEYDOWN,SDLK_LEFT);assert(rtTema()>=0);key(SDL_KEYDOWN,SDLK_RIGHT);key(SDL_KEYDOWN,SDLK_RIGHT);assert(rtTema()==0);
 for(int i=0;i<60;i++)draw();assert(bc.tema==0 && rt.aberto);
 toque(SDLK_RETURN);assert(!rt.aberto && bc.tema==0 && bc.ativo);
 key(SDL_KEYDOWN,SDLK_MENU);assert(rt.aberto && rtTema()==0);
 key(SDL_KEYDOWN,SDLK_DOWN);key(SDL_KEYDOWN,SDLK_RIGHT);assert(rt.tipo==1);
 for(int t=0;t<rt.n;t++) assert(bcTemaVale(rt.lista[t]-1,1));
 // O sorteio para sempre num título da categoria, no foco, e abre o menu dele.
 toque(SDLK_RETURN);assert(so.fase==1 && !rt.aberto && bc.tema==0 && bcGosto.tipo==1);
 segurar=0;
 { char vistos[24][64]; int difer=0;
 for(int v=0;v<24;v++) {
   for(int i=0;i<900 && !fl.aberto;i++) draw();
   assert(fl.aberto && !so.fase && !bc.deslize && !strcmp(fl.titulo,bcAtual()->titulo));
   assert(!strcmp(bcAtual()->genero,BC_TEMA[0].nome) && !bcAtual()->serie);
   snprintf(vistos[v],64,"%s",fl.titulo); if(v && strcmp(vistos[v],vistos[v-1])) difer++;
   fl.foco=FL_SORTEAR; toque(SDLK_RETURN); assert(so.fase==1);
 }
 assert(difer>20); }
 toque(SDLK_AC_BACK);assert(!so.fase && bc.ativo && bc.tema==0);
 // Movimento reduzido: vai direto ao resultado.
 reduz=1;soComecar(0,1);for(int i=0;i<40;i++)draw();assert(fl.aberto);reduz=0;fl.aberto=0;
 // O menu em disco: as setas dão a volta, o OK abre as opções e o Voltar fecha uma camada por vez.
 segurar=3; { int antes=salvo; char alvo[160]; for(int i=0;i<200 && strncmp(bcAtual()->id,"tmdb:",5)==0;i++) {key(SDL_KEYDOWN,SDLK_RIGHT);draw();}
 pedidoAbrir=pedidoTocar=0; strcpy(alvo,bcAtual()->titulo); segura(); draw(); assert(fl.aberto && fl.disco && fl.foco==FL_VER && !di.sub && !strcmp(fl.titulo,alvo));
 key(SDL_KEYDOWN,SDLK_RIGHT);assert(fl.foco==FL_LISTA);key(SDL_KEYDOWN,SDLK_DOWN);assert(fl.foco==FL_NOTA);key(SDL_KEYDOWN,SDLK_DOWN);assert(fl.foco==FL_VISTO);
 key(SDL_KEYDOWN,SDLK_LEFT);assert(fl.foco==FL_SORTEAR);key(SDL_KEYDOWN,SDLK_UP);assert(fl.foco==FL_CATEGORIAS);key(SDL_KEYDOWN,SDLK_UP);assert(fl.foco==FL_VER);
 key(SDL_KEYDOWN,SDLK_LEFT);assert(fl.foco==FL_CATEGORIAS);key(SDL_KEYDOWN,SDLK_RIGHT);key(SDL_KEYDOWN,SDLK_DOWN);assert(fl.foco==FL_VISTO);key(SDL_KEYDOWN,SDLK_UP);assert(fl.foco==FL_VER);
 for(int i=0;i<6;i++) {key(SDL_KEYDOWN,SDLK_LEFT);assert(fl.foco!=FL_VER || i==5);} key(SDL_KEYDOWN,SDLK_RIGHT);assert(fl.foco==FL_LISTA);key(SDL_KEYDOWN,SDLK_LEFT);assert(fl.foco==FL_VER);
 toque(SDLK_RETURN);draw();assert(di.sub && !di.foco && fl.aberto && !pedidoTocar);key(SDL_KEYDOWN,SDLK_LEFT);assert(!di.foco);
 toque(SDLK_AC_BACK);assert(!di.sub && fl.aberto);key(SDL_KEYDOWN,SDLK_UP);assert(di.sub);key(SDL_KEYDOWN,SDLK_DOWN);assert(!di.sub && fl.foco==FL_VER);
 if(fl.id[0]) { toque(SDLK_RETURN);key(SDL_KEYDOWN,SDLK_RIGHT);toque(SDLK_RETURN);assert(pedidoAbrir && !pedidoTocar && !fl.aberto);pedidoAbrir=0;segura();
  toque(SDLK_RETURN);toque(SDLK_RETURN);assert(pedidoTocar && !pedidoAbrir && !fl.aberto);pedidoTocar=0;segura();
  fl.foco=FL_LISTA;toque(SDLK_RETURN);assert(fl.aberto && salvo==!antes);toque(SDLK_RETURN);assert(salvo==antes); }
 fl.foco=FL_CATEGORIAS;toque(SDLK_RETURN);assert(diRoleta() && diTema()==bc.tema);key(SDL_KEYDOWN,SDLK_DOWN);assert(di.nivel);key(SDL_KEYDOWN,SDLK_UP);assert(!di.nivel && di.sub);
 for(int i=0;i<rt.n*2+1;i++){int a=diTema();key(SDL_KEYDOWN,SDLK_LEFT);draw();assert(diTema()!=a && fl.foco==FL_CATEGORIAS);}
 { int quer=0,tipo=rt.tipo;key(SDL_KEYDOWN,SDLK_DOWN);for(int k=0;k<3;k++){key(SDL_KEYDOWN,SDLK_RIGHT);draw();assert(bcTemaVale(diTema(),rt.tipo));}assert(rt.tipo==tipo);(void)quer;key(SDL_KEYDOWN,SDLK_UP);
   toque(SDLK_AC_BACK);assert(!di.sub && !di.nivel && fl.aberto);toque(SDLK_RETURN);assert(diRoleta());key(SDL_KEYDOWN,SDLK_RIGHT); }
 {int quer=diTema();toque(SDLK_RETURN);assert(!fl.aberto && bc.ativo && bc.tema==quer);}
 for(int i=0;i<200;i++)draw();segura();fl.foco=FL_SORTEAR;toque(SDLK_RETURN);assert(di.sub && di.foco==bcGosto.tipo);while(di.foco<2)key(SDL_KEYDOWN,SDLK_LEFT);
 toque(SDLK_RETURN);assert(so.fase==1 && bcGosto.tipo==2 && !fl.aberto);toque(SDLK_AC_BACK); }
 segurar=0;fl.disco=0;
 // Da Home só entram filme e série; "Menu completo" devolve o menu do app.
 assert(!flAbrirHome(-1,0));strcpy(dados[7].tipo,"colecao");assert(!flAbrirHome(7,0));strcpy(dados[7].tipo,"movie");
 assert(flAbrirHome(7,0));fl.foco=FL_MAIS;toque(SDLK_RETURN);assert(classico==1 && !fl.aberto);
 fl.pedido=0;bcFiltrar(-1,0);
 bc_mosaico(0);rede=0;redeErro=1;
 fileiras[0].n=6;nFileiras=1;dados[1].tmdb=dados[0].tmdb;
 strcpy(dados[2].tipo,"series");strcpy(dados[3].titulo,"visto");
 strcpy(dados[4].imdb,dados[5].imdb);
 bc_mosaico(1);draw();assert(bc.n==3);
 bcFiltrar(-1,1);draw();assert(bc.n==2);bcFiltrar(-1,2);draw();assert(bc.n==1&&bcLista[0].serie);bcFiltrar(-1,0);draw();
 sessao++;draw();assert(!bc.ativo&&!temItemFoco);
 for(int i=0;i<MAX_FIL;i++) fileiras[i]=(Fileira){0,41,0,i*41};
 nFileiras=MAX_FIL;bc_mosaico(1);draw();assert(bc.n==MAX_FIL*MAX_CARDS-3);
 remove("mosaico.txt.teste");
 printf("OK: 0..120 titulos sem rede, 1400 passos sem repetir com rede (%d paginas), foco, menu, OK, ficha de fora, voltar, repetidos, categorias, tipos, menu do titulo, menu em disco, roleta e sorteio.\n",pedidos);
}
