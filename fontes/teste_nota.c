// Folha de nota: teclas, valores salvos e desfazer. Extraida por testar.py.
#include <assert.h>
#include <stdio.h>
#include <string.h>
typedef unsigned Uint32; typedef int SDL_Keycode;
enum{SDLK_RETURN=13,SDLK_KP_ENTER=271,SDLK_0=48,SDLK_1,SDLK_2,SDLK_3,SDLK_4,SDLK_5,SDLK_LEFT=1000,SDLK_RIGHT,SDLK_UP,SDLK_DOWN};
#define REACAO_NENHUMA -9
static struct{int aberto,modoDetalhe,modoPainel,passo,estrelas,foco,nota,desfazerFoco;char imdb[24],alvo[40],midia[8],nome[64];float notaA;Uint32 varredura,desde;unsigned long long sessao;}c;
static struct{char id[40],tipo[8];int nota,estado;unsigned tags;unsigned long long sessao;}anterior;
static Uint32 ultimoAgora=100; static int gravada,amigo,desfeitas; static const int VALOR[3]={1,0,-1};
static int reacao_nota(const char*i){(void)i;return gravada;}
static int reacao_nota_trakt(int r){return r==1?8:r==0?5:2;}
static float notaVisivel(void){return c.nota;}
static int respondeAmigo(void){return amigo;}
static void confirmarNota(int n){anterior.nota=gravada;gravada=n;}
static void desfazerNota(const void*x){(void)x;gravada=anterior.nota;desfeitas++;}
static void ilhaacao_botao(int b){assert(b==1);desfazerNota(0);}
#include "nota_extraida.inc"
static void abre(void){memset(&c,0,sizeof c);c.aberto=c.modoDetalhe=c.estrelas=1;strcpy(c.imdb,"tt1");strcpy(c.alvo,"tt1");c.nota=gravada;}
int main(void){
  abre(); assert(folhaAtiva());
  folhaEvento(SDLK_RETURN); assert(gravada==0&&c.aberto&&c.passo==0);       // sem nota, OK nao salva nada
  folhaEvento(SDLK_RIGHT); assert(c.nota==6);
  for(int i=0;i<9;i++)folhaEvento(SDLK_RIGHT); assert(c.nota==10);
  folhaEvento(SDLK_LEFT); folhaEvento(SDLK_RETURN);
  assert(gravada==9&&c.passo==2&&c.desfazerFoco==0);
  folhaEvento(SDLK_RETURN); assert(gravada==9&&!c.aberto&&!desfeitas);       // OK duas vezes nao desfaz
  abre(); assert(c.nota==9&&folhaAtalhos()==4);
  folhaEvento(SDLK_DOWN); folhaEvento(SDLK_RIGHT); folhaEvento(SDLK_RETURN); assert(gravada==5);
  folhaEvento(SDLK_LEFT); folhaEvento(SDLK_RETURN); assert(gravada==9&&!c.aberto);  // desfazer volta a anterior
  abre(); folhaEvento(SDLK_DOWN); for(int i=0;i<6;i++)folhaEvento(SDLK_RIGHT); assert(c.foco==3);
  folhaEvento(SDLK_RETURN); assert(gravada==0&&!c.aberto&&anterior.estado==REACAO_NENHUMA);
  abre(); for(int i=0;i<12;i++)folhaEvento(SDLK_LEFT); assert(c.nota==1);
  folhaEvento(SDLK_4); assert(c.nota==8);
  amigo=1; strcpy(c.nome,"A"); folhaEvento(SDLK_RETURN); assert(c.passo==1&&!folhaAtiva());
  abre(); strcpy(c.alvo,"tt1:1:2"); assert(!folhaAtiva());
  puts("OK: nota pelas estrelas, numeros, atalhos, desfazer, remover, amigo, episodio."); return 0;
}
