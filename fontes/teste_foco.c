#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
typedef uint32_t Uint32;
enum { BC_CAT_TODOS, BC_CAT_FAV, BC_CAT_REC, BC_CAT_JOGOS };
enum { G_PRONTO, G_BAIXANDO, G_PARADO };
typedef struct {const char *id;} GCanal;
static GCanal lista[]={{"Canal A"},{"Canal B"},{"Canal C"},{"Canal D"}};
static int bcZona,bcCatSel,bcGridFoco,nCanais,buscaEstado,pediuCanal,pedRestaurar,estado,bcOkDesde;
static int pedPreview,pedPararPreview,mini,cheio,sala,menu,pedidos;
static char previewId[80];
static const char *tela="guia";
#define G_PREVIEW_ESPERA_MS 600u
static const char *app_tela_nome(void){return tela;}
static int bcListaN(void){return bcCatSel==BC_CAT_TODOS?nCanais:0;}
static GCanal *bcListaCanal(int k){return k>=0 && k<bcListaN()?lista+k:NULL;}
static GCanal *canalPorId(const char *s){for(int i=0;i<nCanais;i++)if(!strcmp(lista[i].id,s))return lista+i;return NULL;}
static GCanal *canalJogo;
static void bcSelecionarCat(int k){bcCatSel=k;}
static int bcGradeAtiva(void){return 1;}
static int player_aberto(void){return cheio;}
static int player_mini_no_guia_ativo(void){return mini;}
static const char *player_id_canal(void){return previewId;}
static int menu_aberto(void){return menu;}
static int wp_em_sala(void){return sala;}
static int previewFocoEh(const char *s){return !strcmp(s,previewId);}
static void previewParar(void){pedPreview=0;pedPararPreview=1;previewId[0]=0;}
static void previewPedir(GCanal *c){assert(!mini);pedidos++;pedPreview=1;strcpy(previewId,c->id);}
#include "guia_tv_foco.inc"
static GCanal *bcJogoCanal(void){return canalJogo;}
int main(void){
  bcAguardarLista=1; bcSeguirFoco(20); assert(!pedidos && !bcZona);
  nCanais=4; bcSeguirFoco(40); assert(bcZona==1);
  bcSeguirFoco(639); assert(!pedidos);
  bcGridFoco=1; bcSeguirFoco(640); bcGridFoco=2; bcSeguirFoco(940);
  bcSeguirFoco(1539); assert(!pedidos);
  bcSeguirFoco(1540); assert(pedidos==1 && !strcmp(previewId,"Canal C"));
  pedPreview=0; mini=1; bcSeguirFoco(2500); assert(!pedPararPreview && pedidos==1);
  bcGridFoco=0; bcSeguirFoco(2550); assert(pedPararPreview);
  mini=0; pedPararPreview=0; bcSeguirFoco(3150); assert(pedidos==2);
  buscaEstado=1; bcSeguirFoco(3200); assert(!pedPreview && pedPararPreview);
  buscaEstado=pedPararPreview=0; bcSeguirFoco(3250); bcOkDesde=3260;
  bcSeguirFoco(4050); assert(pedidos==2);
  bcOkDesde=0; pediuCanal=1; bcSeguirFoco(4100); assert(pedidos==2);
  pediuCanal=0; cheio=1; bcSeguirFoco(5500); assert(pedidos==2);
  cheio=0; bcCatSel=BC_CAT_JOGOS; bcSeguirFoco(6500); assert(pedidos==2 && bcZona==1);
  // Jogos de hoje: a prévia segue o canal do jogo, e voltar do jogo não troca de lista.
  canalJogo=&lista[1]; bcSeguirFoco(6510); bcSeguirFoco(7109); assert(pedidos==2);
  bcSeguirFoco(7110); assert(pedidos==3 && !strcmp(previewId,"Canal B"));
  bcFocarId("Canal B",1); assert(bcCatSel==BC_CAT_JOGOS && bcZona==1);
  canalJogo=NULL; pedPreview=0; pedPararPreview=0; mini=1; bcSeguirFoco(7120); assert(pedPararPreview);
  mini=pedPararPreview=0; pedidos=2;
  bcFocarId("Canal D",1); assert(!bcCatSel && bcGridFoco==3);
  bcSeguirFoco(8000); bcSeguirFoco(8600); assert(pedidos==3 && !strcmp(previewId,"Canal D"));
  pedPreview=0; bcSeguirFoco(16000); assert(pedidos==3);
  bcZona=0; bcSeguirFoco(17000); bcZona=1;
  sala=1; bcSeguirFoco(18000); bcSeguirFoco(19000); assert(pedidos==3);
  sala=0; tela="home"; bcSeguirFoco(20000); bcSeguirFoco(22000); assert(pedidos==3);
  tela="guia"; bcSeguirFoco(UINT32_MAX-200); bcSeguirFoco(398); assert(pedidos==3);
  bcSeguirFoco(399); assert(pedidos==4);
  puts("OK: atraso, carga, troca, busca, OK, tela cheia, jogos, foco, falha, sala, saida e virada do relogio.");
  return 0;
}
