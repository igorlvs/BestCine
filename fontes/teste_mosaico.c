#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <math.h>
#include <stdint.h>
#define MAX_FIL 248
#define MAX_CARDS 41
#define NV_TELA_W 1920.f
#define NV_TELA_H 1080.f
typedef struct {float x,y,w,h;} GfxRect;
typedef struct { char imdb[64],tipo[12],titulo[128],genero[128],meta[128],backdrop[64]; long tmdb; } CatItem;
typedef struct {int tipo,n,stackN,ini;} Fileira;
typedef struct {int indice; GfxRect rect; const char *titulo,*arte,*genero,*meta;} Item;
typedef int SDL_Keycode;
typedef struct {int type;struct {struct {int sym;} keysym;int repeat;} key;} SDL_Event;
typedef unsigned GLuint;
enum {FILEIRA_SOCIAL=8,FILEIRA_CATALOGOS,SDL_KEYDOWN,SDL_KEYUP,SDLK_ESCAPE,SDLK_DELETE,SDLK_AC_BACK,SDLK_BACKSPACE,SDLK_LEFT,SDLK_RIGHT,SDLK_UP,SDLK_DOWN,SDLK_RETURN,SDLK_KP_ENTER,SDLK_SPACE,TXT_BODY,TXT_TITULO3,TXT_CAPTION,GFX_AVATAR};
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
typedef struct {int w,h;} TxtLinha;
#define txt_linha_corta(...) ((TxtLinha){0,0})
#define txt_desenhar(...)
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
static int desenho[41*248];
#define ponteiro_alvo(x,y,w,h,fn,t,p,l) assert((p)>=0 && (p)<bc.n && (++desenho[p]==1 || bc.n>=9))
#include "mosaico.inc"
static void key(int type,int sym) {SDL_Event e={type,{{sym},0}};bcEvento(&e);}
static void draw(void){memset(desenho,0,sizeof desenho);bcAtualizar(.016f);bcDesenhar();}
int main(void) {
 for(int i=0;i<MAX_FIL*MAX_CARDS;i++) {
  sprintf(dados[i].imdb,"tt%d",i); sprintf(dados[i].titulo,"Teste %d",i);
  strcpy(dados[i].tipo,"movie");dados[i].tmdb=i+1;
 }
 for(int n=0;n<=120;n++){
  bc_mosaico(0);nFileiras=1+n/41;
  for(int i=0;i<nFileiras;i++)fileiras[i]=(Fileira){0,i==nFileiras-1?n%41:41,0,i*41};
  bc_mosaico(1);draw(); assert(bc.n==n);
  pedidoAbrir=pedidoMenu=0;
  key(SDL_KEYUP,SDLK_RETURN);assert(!pedidoAbrir);
  key(SDL_KEYDOWN,SDLK_UP);assert(pedidoMenu);
  if(n){
    for(int i=0;i<3*n;i++){ key(SDL_KEYDOWN,SDLK_RIGHT);draw();assert(bc.pos==(i+1)%n); }
    key(SDL_KEYDOWN,SDLK_LEFT);assert(bc.pos==n-1);
    for(int i=0;i<8;i++){key(SDL_KEYDOWN,SDLK_DOWN);draw();}
    char id[64];strcpy(id,bc.id); rev++;draw();assert(!strcmp(id,bc.id));
    key(SDL_KEYDOWN,SDLK_RETURN);key(SDL_KEYUP,SDLK_RETURN);assert(pedidoAbrir&&temItemFoco);
    assert(!strcmp(dados[itemFoco.indice].imdb,id));
    reduz=1; key(SDL_KEYDOWN,SDLK_RIGHT);assert(!bc.deslize&&!bc.subida);reduz=0;
  }
  key(SDL_KEYDOWN,SDLK_AC_BACK);assert(!bc.ativo);
 }
 fileiras[0].n=6;nFileiras=1;dados[1].tmdb=dados[0].tmdb;
 strcpy(dados[2].tipo,"series");strcpy(dados[3].titulo,"visto");
 strcpy(dados[4].imdb,dados[5].imdb);
 bc_mosaico(1);draw();assert(bc.n==2);
 sessao++;draw();assert(!bc.ativo&&!temItemFoco);
 for(int i=0;i<MAX_FIL;i++) fileiras[i]=(Fileira){0,41,0,i*41};
 nFileiras=MAX_FIL;bc_mosaico(1);draw();assert(bc.n==MAX_FIL*MAX_CARDS-4);
 puts("OK: 0..120 titles, 21780 steps, focus, menu, OK, back, changes, duplicates, max rows.");
}
