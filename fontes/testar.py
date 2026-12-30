"""Testa o manipulador SDL da versão incluída aqui com eventos sintéticos."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import re, tempfile, subprocess, sys
root=Path(__file__).resolve().parent
orig=(root/'guia_bestcine.inc').read_text('utf8')
event=orig[orig.index('static int bcGradeEvento('):orig.index('#include "guia_vidro.inc"')]
mock=r'''
#define main cenarios_de_foco
#include "teste_foco.c"
#undef main
typedef int SDL_Keycode;
typedef struct {int type; struct { int repeat; struct {int sym, scancode;} keysym; } key; } SDL_Event;
enum { SDL_KEYUP=1,SDL_KEYDOWN,SDLK_RETURN,SDLK_KP_ENTER,SDLK_AC_BACK,SDLK_ESCAPE,
       SDLK_BACKSPACE,SDLK_DELETE,NV_SCANCODE_BACK,SDLK_UP,SDLK_DOWN,SDLK_LEFT,SDLK_RIGHT,
       SDLK_PAGEUP,SDLK_PAGEDOWN };
int bcOkLongo,bcJogoSel,bcJogoAberto=-1,bcJogoChipSel,bcSportChipFoco,bcTopoFoco;
int saiu,atualizou;
#define SDL_GetTicks() 123
#define bcJogosVisiveisN() 0
#define bcJogoAbrirChip(...)
#define bcJogosVisivelIdx(i) 0
#define bcJogoChipsObter(...) 0
#define pedirCanal(c) (pediuCanal++)
#define bcPonteiroSportAtivar(...)
#define bcAreaDireitaTemItens() (bcListaN()>0)
#define buscaAbrir() (buscaEstado=1)
#define bcJogosIniciar(i)
#define glem_aviso_curto(s)
#define guia_recarregar(i) (atualizou++)
#define sair() (saiu++)
#define bcAjustarFoco()
#define bcTotalCats() 4
#define bcPosDaCat(i) (i)
#define bcSelecionarPos(i) bcSelecionarCat(i)
#define bcJogosSportChips(...) 0
#include <math.h>
#ifndef NV_TELA_W
#define NV_TELA_W 1920.0f
#endif
#include "medidas_sem_video.h"
'''
cases=r'''
static void tecla(int k,int tipo) {
  SDL_Event e={0};e.type=tipo;e.key.keysym.sym=k;assert(bcGradeEvento(&e));
}
#define mover(k) tecla(SDLK_##k,SDL_KEYDOWN)
#define soltar() tecla(SDLK_RETURN,SDL_KEYUP)
int main(void){
  bcZona=1;
  if (BC_COLS==4) {                 // tela larga: quatro canais por linha
    nCanais=6;
    mover(RIGHT);mover(RIGHT);mover(RIGHT);mover(RIGHT);assert(bcGridFoco==3);
    mover(DOWN);assert(bcGridFoco==5);mover(UP);assert(bcGridFoco==1);
    mover(LEFT);mover(LEFT);assert(bcZona==0);
    puts("OK: tela larga com quatro colunas.");
    return 0;
  }
  nCanais=4;
  mover(RIGHT);mover(RIGHT);mover(RIGHT);assert(bcGridFoco==2);
  mover(DOWN);assert(bcGridFoco==3);
  mover(DOWN);assert(bcGridFoco==3);
  mover(UP);assert(bcGridFoco==0);
  mover(LEFT);assert(bcZona==0);
  mover(UP);assert(bcZona==2 && !bcTopoFoco);
  mover(RETURN);soltar();assert(buscaEstado==1);buscaEstado=0;
  mover(RIGHT);mover(RETURN);soltar();assert(atualizou==1);
  mover(DOWN);assert(bcZona==1);
  mover(RETURN);assert(!pediuCanal);bcOkLongo=1;soltar();assert(!pediuCanal);
  mover(RETURN);soltar();assert(pediuCanal==1);
  mover(PAGEDOWN);assert(bcGridFoco==3);
  mover(PAGEUP);assert(bcGridFoco==0);
  mover(AC_BACK);assert(saiu==1);
  puts("OK: setas, ultima linha parcial, categorias, busca, atualizar, OK curto/longo, paginas, voltar.");
  return 0;
}
'''
with tempfile.TemporaryDirectory() as tmp:
    path=Path(tmp)
    (path/'medidas_sem_video.h').write_text(orig[:orig.index('#define BC_CAT_TODOS')],'utf8')
    c=path/'controle.c'
    c.write_text(mock+event+cases,'utf8')
    nota=(root/'reacao.c').read_text('utf8')
    (path/'nota_extraida.inc').write_text(nota[nota.index('static int folhaAtiva('):nota.index('int reacao_evento(const SDL_Event')],'utf8')
    fonte=(root/'atualizacao.c').read_text('utf8')
    partes=re.findall(r'^#define (?:AT_URL|AT_APK_SUFIXO) .*$',fonte,re.M)[:2]
    for f in ('maisNova','textoJson','hashAntesDe','acharAnexo'):
        partes.append(re.search(rf'^static (?:int|void) {f}\(.*?^}}$',fonte,re.M|re.S)[0])
    (path/'atualizacao_extraida.inc').write_text('\n'.join(partes),'utf8')
    def rodar(item):
        nome,arq,extra=item
        exe=path/(nome+'.exe')
        subprocess.run([*sys.argv[1:],*extra,'-I',str(root),'-I',tmp,str(arq),'-o',str(exe)],check=True)
        return subprocess.run([str(exe)],check=True,capture_output=True,text=True,encoding='utf8').stdout
    casos=[('formato',root/'teste_formato.c',[]),('atualizacao',root/'teste_atualizacao.c',[]),('nota',root/'teste_nota.c',[]),('foco',root/'teste_foco.c',[]),('mosaico',root/'teste_mosaico.c',[]),
           ('controle',c,[]),('controle_largo',c,['-DNV_TELA_W=2340.0f'])]
    with ThreadPoolExecutor(5) as fila:
        for saida in fila.map(rodar,casos):
            print('\n'.join(l for l in saida.splitlines() if not l.startswith('[')))
