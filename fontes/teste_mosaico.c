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
typedef struct { char imdb[64],tipo[12],titulo[128],genero[128],meta[128],backdrop[64]; long tmdb; } CatItem;
typedef struct {char title[128],base[600],type[8],catId[96],genre[96],addonId[96],prov[8],tmdbTipo[16];long tmdbId;char midia[8],ordenar[48],ordem[8];long traktLista;char filtros[1024];} ColSource;
typedef struct {int tipo,n,stackN,ini;} Fileira;
typedef struct {int indice; GfxRect rect; const char *titulo,*arte,*genero,*meta;} Item;
typedef int SDL_Keycode;
typedef struct {int type;struct {struct {int sym;} keysym;int repeat;} key;} SDL_Event;
typedef unsigned GLuint;
enum {FILEIRA_SOCIAL=8,FILEIRA_CATALOGOS,SDL_KEYDOWN,SDL_KEYUP,SDLK_ESCAPE,SDLK_DELETE,SDLK_AC_BACK,SDLK_BACKSPACE,SDLK_LEFT,SDLK_RIGHT,SDLK_UP,SDLK_DOWN,SDLK_RETURN,SDLK_KP_ENTER,SDLK_SPACE,TXT_BODY,TXT_TITULO3,TXT_CAPTION,GFX_AVATAR,GFX_SNAP};
static int nFileiras,temItemFoco,temAncoraFoco,temCartaoFoco,pedidoAbrir,pedidoMenu,reduz;
static uint64_t sessao=0x100000002ULL;
static unsigned bcFileirasRev,rev;
static GfxRect ancoraFoco;
static Fileira fileiras[MAX_FIL];
static CatItem dados[MAX_FIL*MAX_CARDS];
static Item itemFoco;
#define SDL_GetTicks() 456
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
#define desc_titulo_buscando() 0
static void desc_pedir_titulo_semente(const char *i,long t,const char *k,const char *n,const char *a,const char *p){(void)i;(void)a;(void)p;assert((!strcmp(k,"movie")||!strcmp(k,"series"))&&*n);fichaTipo=k;ficha=t;fichas++;}
static int naTela[MAX_FIL*MAX_CARDS+40000],quadro;
#define ponteiro_alvo(x,y,w,h,fn,t,c,l) do { if((void*)t!=(void*)bcToque) break; int q=bcQual(bcTrilha(l),c); assert(q>=0 && q<bc.n && naTela[q]!=quadro); naTela[q]=quadro; } while(0)
#include "mosaico.inc"
static void key(int type,int sym) {SDL_Event e={type,{{sym},0}};bcEvento(&e);}
static void draw(void){quadro++;bcAtualizar(.016f);bcDesenhar();}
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
  // A barra abre com o foco; dela se sobe ao menu ou se desce ao mural.
  assert(bc.barra==2); key(SDL_KEYDOWN,SDLK_UP);assert(bc.barra==1&&!pedidoMenu);
  key(SDL_KEYDOWN,SDLK_UP);assert(pedidoMenu);
  key(SDL_KEYDOWN,SDLK_DOWN);key(SDL_KEYDOWN,SDLK_DOWN);assert(!bc.barra);
  key(SDL_KEYDOWN,SDLK_UP);assert(bc.barra==2);key(SDL_KEYDOWN,SDLK_DOWN);assert(!bc.barra);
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
  key(SDL_KEYDOWN,SDLK_AC_BACK);assert(bc.ativo && bc.barra==2);
  key(SDL_KEYDOWN,SDLK_AC_BACK);assert(!bc.ativo && !bcLista);
 }
 // Com rede: centenas de passos para cada lado, sempre um filme novo.
 redeErro=0;rede=1;filas(100);bc_mosaico(1);bc.barra=0;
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
 for(int i=0;i<bc.n;i++) for(int j=i+1;j<bc.n;j++) assert(strcmp(bcLista[i].id,bcLista[j].id));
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
  bcFiltrar(-1,tipo); bcFiltrar(t,tipo); assert(bc.tema==t && !bc.n && bc.barra==0);
  const char *g=tipo==2?BC_TEMA[t].serie:BC_TEMA[t].filme;
  redeTv=redeFilme=fora=0; quer=tipo?g:NULL;
  for(int i=0;i<200;i++) { draw(); if(!(i%9)) key(SDL_KEYDOWN,SDLK_RIGHT); }
  assert(bc.n>40 && !fora && (tipo!=1||!redeTv) && (tipo!=2||!redeFilme));
  for(int i=0;i<bc.n;i++) assert(!strcmp(bcLista[i].genero,BC_TEMA[t].nome) && (!tipo||bcLista[i].serie==tipo-1));
 }
 quer=NULL;
 // Só Novelas existe em séries: trocar para filmes volta para Tudo.
 for(int t=0;t<BC_NTEMA;t++) if(!BC_TEMA[t].filme) { bcFiltrar(t,2); bcFiltrar(t,1); assert(bc.tema==-1); }
 // Pela barra: direita anda, OK aplica e desce para o mural.
 bcFiltrar(-1,0); bcBarraFoco(2); key(SDL_KEYDOWN,SDLK_RIGHT);
 key(SDL_KEYDOWN,SDLK_RETURN);key(SDL_KEYUP,SDLK_RETURN);assert(bc.tema==0&&!bc.barra);
 assert(!desfoque); bcBarraFoco(1); for(int i=0;i<9;i++) key(SDL_KEYDOWN,SDLK_RIGHT);
 key(SDL_KEYDOWN,SDLK_RETURN);key(SDL_KEYUP,SDLK_RETURN);assert(desfoque&&bc.barra==1);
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
 printf("OK: 0..120 titulos sem rede, 1400 passos sem repetir com rede (%d paginas), foco, menu, OK, ficha de fora, voltar, repetidos, categorias e tipos.\n",pedidos);
}
