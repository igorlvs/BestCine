// Mosaico • um mural sem fim. Começa pelos filmes que a Home já publicou e
// segue pelo catálogo amplo do TMDB, página por página, conforme a pessoa anda
// para os lados. Cada coluna recebe títulos próprios nas duas direções: nenhum
// filme volta, porque nada dá a volta. O centro é nítido; as laterais somem em
// desfoque. Reentrar pelo menu sorteia outra sequência.
//
// O mural guarda cópias LEVES (texto e endereço da arte), nunca ponteiros nem
// índices do catálogo: o catálogo troca de bloco quando quer.
#define BC_TRILHAS   6          // linhas do mural; cinco cabem na tela
#define BC_MAX       18000      // teto de títulos numa visita (cerca de 9 MB)
#define BC_COLUNAS   (BC_MAX/BC_TRILHAS+64)
#define BC_CHAVES    131072u    // tabela de repetidos, potência de dois
#define BC_VAO       274
#define BC_DESCANSO  4.0f       // segundos antes de tentar a rede de novo
typedef struct {
  char *id,*titulo,*meta,*genero,*capa,*cena;   // um bloco só, preso em id
  long tmdb; float vida;                        // vida: 0..1, a arte chegando
} BcFilme;
static struct {
  int ativo, pronto, n, col, linha, ok;
  unsigned cat, fil, rev, semente, volta;
  uint64_t sessao;
  float deslize, vDeslize, subida, vSubida, tamanho, tempo, toque, entrada, limite;
  // Rede: uma página por vez, sempre de uma fonte sorteada.
  int pedido, fonte, erros, secou;
  float espera;
  // Qual bloco de seis filmes mora em cada coluna: [0] centro e direita, [1] esquerda.
  int blocos, nCol[2];
  float abrindo;
  // Luz de fundo tirada da cena do filme em foco.
  int luzA, luzB; float luz;
} bc;
static BcFilme *bcLista;
static int bcCap, bcColuna[2][BC_COLUNAS];
static unsigned bcTabela[BC_CHAVES];
static unsigned bcSorteio;

// As fontes: cada gênero em cada época, mais o que está em alta. São 127
// listas, e o TMDB entrega até 500 páginas de vinte em cada uma.
static const struct { int id; const char *nome; } BC_GEN[] = {
  {28,"Ação"},{12,"Aventura"},{16,"Animação"},{35,"Comédia"},{80,"Crime"},{99,"Documentário"},
  {18,"Drama"},{10751,"Família"},{14,"Fantasia"},{36,"História"},{27,"Terror"},{10402,"Música"},
  {9648,"Mistério"},{10749,"Romance"},{878,"Ficção científica"},{53,"Suspense"},{10752,"Guerra"},{37,"Faroeste"} };
static const struct { const char *de,*ate; int votos; } BC_EPOCA[] = {
  {"2023-01-01","",25},{"2016-01-01","2022-12-31",60},{"2008-01-01","2015-12-31",60},
  {"2000-01-01","2007-12-31",50},{"1990-01-01","1999-12-31",40},{"1975-01-01","1989-12-31",30},
  {"1920-01-01","1974-12-31",25} };
#define BC_NGEN ((int)(sizeof BC_GEN/sizeof *BC_GEN))
#define BC_NEPO ((int)(sizeof BC_EPOCA/sizeof *BC_EPOCA))
#define BC_FONTES (BC_NGEN*BC_NEPO+1)
static short bcPagina[BC_FONTES];    // próxima página; -1 = a lista acabou

static unsigned bcMistura(unsigned x) {
  x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu;
  return x ^ (x >> 16);
}
static void bcSoltar(void) {
  for(int i=0;i<bc.n;i++) free(bcLista[i].id);
  free(bcLista); bcLista=NULL; bcCap=0; bc.n=0;
}
void bc_mosaico(int ativo) {
  if (!!ativo == bc.ativo) return;
  bcSoltar();
  memset(&bc,0,sizeof bc);
  memset(bcTabela,0,sizeof bcTabela);
  for(int i=0;i<BC_FONTES;i++) bcPagina[i]=1;
  bc.ativo=!!ativo; bc.fonte=-1; bc.luzA=bc.luzB=-1; bc.luz=1;
  bc.sessao=perfis_sessao_geracao();
  bc.semente=bcMistura(SDL_GetTicks()+(++bcSorteio)*2654435761u);
  temAncoraFoco=temItemFoco=temCartaoFoco=0;
}
int bc_mosaico_ativo(void) { return bc.ativo; }

// --- entrada de títulos ------------------------------------------------------
static unsigned bcHash(unsigned h,const char *s) {
  for(const unsigned char *p=(const unsigned char*)s;*p;p++) h=(h^*p)*16777619u;
  return h;
}
static int bcMarcar(unsigned h,int gravar) {
  unsigned k;
  h=bcMistura(h); if(!h) h=1;
  for(k=h&(BC_CHAVES-1);bcTabela[k];k=(k+1)&(BC_CHAVES-1)) if(bcTabela[k]==h) return 1;
  if(gravar) bcTabela[k]=h;
  return 0;
}
// O mesmo filme chega com IDs diferentes de cada provedor: vale o ID, o número
// do TMDB ou o par título e ano. Conhecido por qualquer um deles, não entra.
static int bcNovo(const CatItem *ci) {
  unsigned h[3]; int n=0,ano=0,letras=0;
  long tmdb=ci->tmdb>0?ci->tmdb:!strncmp(ci->imdb,"tmdb:",5)?atol(ci->imdb+5):0;
  h[n++]=bcHash(2166136261u,ci->imdb);
  if(tmdb>0) h[n++]=bcMistura((unsigned)tmdb)^0x51ed270bu;
  for(const char *p=ci->meta;p[0]&&p[1]&&p[2]&&p[3];p++)
    if((p[0]=='1'||p[0]=='2')&&p[1]>='0'&&p[1]<='9'&&p[2]>='0'&&p[2]<='9'&&p[3]>='0'&&p[3]<='9') {
      ano=(p[0]-'0')*1000+(p[1]-'0')*100+(p[2]-'0')*10+p[3]-'0'; break;
    }
  if(ano) {
    unsigned t=0x9e3779b9u;
    for(const unsigned char *p=(const unsigned char*)ci->titulo;*p;p++) {
      unsigned c=*p>='A'&&*p<='Z'?*p+32u:*p;
      if((c>='a'&&c<='z')||(c>='0'&&c<='9')||c>=128) { t=(t^c)*16777619u; letras++; }
    }
    if(letras) h[n++]=bcMistura(t)+(unsigned)ano*7919u;
  }
  for(int i=0;i<n;i++) if(bcMarcar(h[i],0)) return 0;
  for(int i=0;i<n;i++) bcMarcar(h[i],1);
  return 1;
}
static int bcGuardar(const CatItem *ci,const char *genero) {
  const char *capa,*v[6]; size_t t[6],soma=0; char *b; BcFilme *f;
  if(bc.n>=BC_MAX || !ci->imdb[0] || !ci->titulo[0] || strcmp(ci->tipo,"movie") || filmeVistoOculto(ci)) return 0;
  capa=arte_por_formato(ci,0);
  if(!capa || !*capa) capa=ci->backdrop;
  if(genero && !*capa) return 0;               // da rede, só entra com imagem
  if(!bcNovo(ci)) return 0;
  if(bc.n==bcCap) {
    int cap=bcCap?bcCap*2:256;
    BcFilme *novo=realloc(bcLista,(size_t)cap*sizeof *novo);
    if(!novo) return 0;
    bcLista=novo; bcCap=cap;
  }
  v[0]=ci->imdb; v[1]=ci->titulo; v[2]=ci->meta; v[3]=genero?genero:ci->genero; v[4]=capa; v[5]=ci->backdrop;
  for(int i=0;i<6;i++) soma+=t[i]=strlen(v[i])+1;
  if(!(b=malloc(soma))) return 0;
  f=&bcLista[bc.n];
  memset(f,0,sizeof *f);
  { char **d[6]={&f->id,&f->titulo,&f->meta,&f->genero,&f->capa,&f->cena};
    for(int i=0;i<6;i++) { memcpy(b,v[i],t[i]); *d[i]=b; b+=t[i]; } }
  f->tmdb=ci->tmdb>0?ci->tmdb:!strncmp(ci->imdb,"tmdb:",5)?atol(ci->imdb+5):0;
  bc.n++;
  return 1;
}
// Embaralha só o que acabou de entrar: quem já está no mural não sai do lugar.
static void bcEmbaralhar(int de) {
  for(int i=bc.n-1;i>de;i--) {
    int j=de+(int)(bcMistura(bc.semente+(unsigned)i*2654435761u)%(unsigned)(i-de+1));
    BcFilme t=bcLista[i]; bcLista[i]=bcLista[j]; bcLista[j]=t;
  }
}
static void bcSincronizar(void) {
  int de;
  if (!bc.ativo) return;
  if (bc.sessao!=perfis_sessao_geracao()) { bc_mosaico(0); return; }
  if (bc.pronto && bc.cat==cat_revisao() && bc.fil==fil_revisao() && bc.rev==bcFileirasRev) return;
  bc.cat=cat_revisao(); bc.fil=fil_revisao(); bc.rev=bcFileirasRev; bc.pronto=1;
  de=bc.n;
  for (int r=0;r<nFileiras && r<MAX_FIL;r++) {
    const Fileira *f=&fileiras[r];
    if (f->tipo==FILEIRA_SOCIAL || f->tipo==FILEIRA_CATALOGOS) continue;
    int n=f->stackN?f->stackN:f->n;
    for(int c=0;c<n && c<MAX_CARDS;c++) {
      int idx=fileiraItemIndice(f,c);
      const CatItem *ci=idx<0?NULL:cat_item_exato(idx);
      if(ci) bcGuardar(ci,NULL);
    }
  }
  bcEmbaralhar(de);
}

// --- o mural -----------------------------------------------------------------
static float bcEscala(void) { return fminf(NV_TELA_H/1080.f,NV_TELA_W/1060.f); }
static int bcAlcance(void) {   // colunas visíveis de cada lado, com folga
  int a=(int)ceilf(NV_TELA_W*.5f/(BC_VAO*bcEscala()))+1;
  return a<3?3:a>9?9:a;
}
static int bcTrilha(int l) { return ((bc.linha+l)%BC_TRILHAS+BC_TRILHAS)%BC_TRILHAS; }
static int bcAcabou(void) { return bc.secou || bc.n>=BC_MAX; }
// A coluna recebe o próximo bloco quando chega perto da tela, e fica com ele.
static int bcEntregar(int col) {
  int lado=col<0, c=lado?-col-1:col;
  if(c<bc.nCol[lado]) return 1;
  if(c>bc.nCol[lado] || c>=BC_COLUNAS) return 0;
  if(bc.blocos*BC_TRILHAS>=bc.n) return 0;
  if((bc.blocos+1)*BC_TRILHAS>bc.n && !bcAcabou() && bc.erros<2) return 0;   // espera completar
  bcColuna[lado][bc.nCol[lado]++]=bc.blocos++;
  return 1;
}
static void bcDistribuir(void) {
  int a=bcAlcance()+1;
  for(int d=0;d<=a;d++) { bcEntregar(bc.col+d); bcEntregar(bc.col-d); }
}
static int bcQual(int trilha,int col) {
  // Num bloco incompleto o centro da tela enche primeiro.
  static const int ordem[BC_TRILHAS]={0,1,3,5,4,2};
  int lado=col<0, c=lado?-col-1:col, i;
  if(c>=bc.nCol[lado]) return -1;
  i=bcColuna[lado][c]*BC_TRILHAS+ordem[trilha];
  return i<bc.n?i:-1;
}
static BcFilme *bcFilme(int trilha,int col) { int i=bcQual(trilha,col); return i<0?NULL:&bcLista[i]; }
static BcFilme *bcAtual(void) { return bc.ativo?bcFilme(bc.linha,bc.col):NULL; }

// --- a rede ------------------------------------------------------------------
static void bcPedir(void) {
  ColSource s; int k=-1;
  // As primeiras páginas vêm do que está em alta; depois, sorteio. Uma lista que
  // não respondeu fica para depois: a rede guarda a falha dela por um tempo.
  if(!bc.erros && bcPagina[BC_FONTES-1]>0 && bcPagina[BC_FONTES-1]<=3) k=BC_FONTES-1;
  else for(int t=0;t<BC_FONTES;t++) {
    unsigned x=bcMistura(bc.semente+(++bc.volta)*2654435761u);
    int g=(int)(x%(unsigned)BC_NGEN), a=(int)((x>>8)%(unsigned)BC_NEPO), b=(int)((x>>16)%(unsigned)BC_NEPO);
    int c=(a<b?a:b)*BC_NGEN+g;                 // o menor de dois dados: puxa para o recente
    if(bcPagina[c]>0) { k=c; break; }
  }
  if(k<0) for(int i=0;i<BC_FONTES;i++) if(bcPagina[i]>0) { k=i; break; }
  if(k<0) { bc.secou=1; return; }
  bc.fonte=k;
  memset(&s,0,sizeof s);
  snprintf(s.prov,sizeof s.prov,"tmdb");
  snprintf(s.midia,sizeof s.midia,"MOVIE");
  snprintf(s.ordenar,sizeof s.ordenar,"popularity.desc");
  // "bc" só diferencia uma página da outra para o carregador, que reaproveita
  // a lista quando a fonte é idêntica; o TMDB nunca recebe esse campo.
  if(k==BC_FONTES-1) snprintf(s.filtros,sizeof s.filtros,"{\"voteCountGte\":80,\"bc\":%d}",bcPagina[k]);
  else {
    int e=k/BC_NGEN;
    int u=snprintf(s.filtros,sizeof s.filtros,"{\"withGenres\":\"%d\",\"voteCountGte\":%d,\"releaseDateGte\":\"%s\"",
                   BC_GEN[k%BC_NGEN].id,BC_EPOCA[e].votos,BC_EPOCA[e].de);
    if(BC_EPOCA[e].ate[0]) u+=snprintf(s.filtros+u,sizeof s.filtros-(size_t)u,",\"releaseDateLte\":\"%s\"",BC_EPOCA[e].ate);
    snprintf(s.filtros+u,sizeof s.filtros-(size_t)u,",\"bc\":%d}",bcPagina[k]);
  }
  desc_vertudo_fonte_desde(&s,bcPagina[k]);
  bc.pedido=1;
}
static void bcReceber(void) {
  static CatItem it;
  int n=desc_vertudo_n(),de=bc.n,k=bc.fonte;
  bc.pedido=0;
  if(desc_vertudo_erro() || (!n && !desc_vertudo_fim())) { bc.erros++; bc.espera=bc.erros<2?.6f:BC_DESCANSO; printf("[mosaico] fonte %d sem resposta (erro %d)\n",k,desc_vertudo_erro()); fflush(stdout); return; }
  for(int i=0;i<n;i++) if(desc_vertudo_item(i,&it))
    bcGuardar(&it,k==BC_FONTES-1?"Em alta":BC_GEN[k%BC_NGEN].nome);
  bcEmbaralhar(de);
  bc.erros=0;
  printf("[mosaico] fonte %d pagina %d: %d recebidos, %d novos, %d no mural\n",k,bcPagina[k],n,bc.n-de,bc.n); fflush(stdout);
  bcPagina[k]=desc_vertudo_fim() || bcPagina[k]>=500 ? -1 : (short)(bcPagina[k]+1);
}
static void bcBuscar(float dt) {
  int sobra;
  if(bc.espera>0) { bc.espera=fmaxf(0,bc.espera-dt); return; }
  if(desc_vertudo_carregando()) return;
  if(bc.pedido) bcReceber();
  sobra=bc.n-bc.blocos*BC_TRILHAS;
  // Umas vinte colunas prontas adiante: a rede chega antes da pessoa.
  if(!bcAcabou() && bc.espera<=0 && sobra<BC_TRILHAS*20) bcPedir();
}

// --- foco e ações ------------------------------------------------------------
static float bcY(int l) { return NV_TELA_H*.49f+(l+bc.subida)*245*bcEscala(); }
static GfxRect bcCirculo(float x,float y,float d) { return (GfxRect){x-d*.5f,y-d*.5f,d,d}; }
static int bcIndiceCatalogo(const BcFilme *f) {
  // Chamada a cada quadro: a procura só se repete quando o foco ou o catálogo muda.
  static const BcFilme *de; static unsigned rev; static int achado; static long quem;
  const CatItem *ci;
  if(!f) return -1;
  if(de!=f || rev!=cat_revisao() || quem!=(long)bc.semente) {
    de=f; rev=cat_revisao(); quem=(long)bc.semente;
    achado=cat_indice_por_imdb(f->id);
  }
  ci=achado<0?NULL:cat_item_exato(achado);
  return ci && !strcmp(ci->tipo,"movie") && !strcmp(ci->imdb,f->id) ? achado : -1;
}
static void bcPublicar(GfxRect r,int abrir) {
  const BcFilme *f=bcAtual();
  const CatItem *ci; int i;
  if(!f || bc.sessao!=perfis_sessao_geracao()) return;
  ancoraFoco=r; temAncoraFoco=1; temCartaoFoco=0; temItemFoco=0;
  i=bcIndiceCatalogo(f);
  if(i>=0) {
    ci=cat_item_exato(i);
    itemFoco.indice=i; itemFoco.rect=r; itemFoco.arte=arte_por_formato(ci,0);
    itemFoco.titulo=ci->titulo; itemFoco.genero=ci->genero; itemFoco.meta=ci->meta;
    publicarItemFoco();
    if(abrir) pedidoAbrir=1;
  } else if(abrir && f->tmdb>0 && !desc_titulo_buscando()) {
    // Ainda não está no catálogo: a ficha vem do TMDB e a página abre sozinha.
    desc_pedir_titulo_semente("",f->tmdb,"movie",f->titulo,f->meta,f->capa);
    bc.abrindo=.001f;
  }
}
static void bcConfirmar(void) {
  if(bcAtual()) bcPublicar(bcCirculo(NV_TELA_W*.5f,bcY(0),266*bcEscala()),1);
}
static void bcMover(int linha,int col) {
  int nova,c;
  float passo;
  if(!linha && !col) return;
  bcDistribuir();
  nova=bcTrilha(linha); c=bc.col+col;
  bc.ok=0;
  if(!bcFilme(nova,c)) {
    // Fim do que chegou: cede um pouco e volta, em vez de travar ou repetir.
    if(!ajustes_animacoes_reduzidas()) { bc.deslize=anim_clamp(bc.deslize+col*.16f,-1.6f,1.6f); bc.subida=anim_clamp(bc.subida+linha*.10f,-1,1); }
    bc.limite=1;
    return;
  }
  passo=col+((nova&1)-(bc.linha&1))*.5f;
  bc.subida=anim_clamp(bc.subida+linha,-1.2f,1.2f);
  bc.deslize=anim_clamp(bc.deslize+passo,-1.6f,1.6f);
  bc.col=c; bc.linha=nova; bc.tamanho=0; bc.abrindo=0;
  if(ajustes_animacoes_reduzidas()) {bc.subida=bc.deslize=bc.vSubida=bc.vDeslize=0; bc.tamanho=1;}
  bcDistribuir();
}
static void bcToque(int col,int l) {
  int t=bcTrilha(l);
  if(!bc.ativo || !bcFilme(t,col)) return;
  bc.col=col; bc.linha=t; bc.subida=bc.deslize=bc.vSubida=bc.vDeslize=0; bc.abrindo=0;
  bcConfirmar();
}
static void bcEvento(const SDL_Event *e) {
  if(e->type!=SDL_KEYDOWN && e->type!=SDL_KEYUP) return;
  bcSincronizar();
  if(!bc.ativo) return;
  bcDistribuir();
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
  if(k==SDLK_UP && !bc.linha) {pedidoMenu=1;return;}
  if(k==SDLK_UP || k==SDLK_DOWN) bcMover(k==SDLK_UP?-1:1,0);
  else if(k==SDLK_LEFT || k==SDLK_RIGHT) bcMover(0,k==SDLK_LEFT?-1:1);
}
static void bcAtualizar(float dt) {
  int semMov=ajustes_animacoes_reduzidas();
  bcSincronizar();
  if(!bc.ativo) return;
  bcBuscar(dt);
  bcDistribuir();
  if(!semMov && !gfx_efeitos_minimos()) bc.tempo=fmodf(bc.tempo+dt,62.831853f);
  if(semMov) { bc.deslize=bc.subida=0; bc.entrada=bc.tamanho=1; }
  else {
    bc.deslize=anim_mola2(&bc.vDeslize,bc.deslize,0,dt,17);
    bc.subida=anim_mola2(&bc.vSubida,bc.subida,0,dt,17);
    bc.tamanho=anim_mola(bc.tamanho,1,dt,14);
    bc.entrada=fminf(1,bc.entrada+dt*1.25f);
  }
  bc.limite=fmaxf(0,bc.limite-dt*2.2f);
  if(bc.abrindo>0) { bc.abrindo+=dt; if(bc.abrindo>.4f && !desc_titulo_buscando()) bc.abrindo=0; }
}

// --- desenho -----------------------------------------------------------------
static void bcTexto(int fonte,const char *texto,float x,float y,float largura,int secundario,float a) {
  TxtLinha t=txt_linha_corta(fonte,texto,secundario?191:248,secundario?205:249,secundario?226:255,255,largura);
  txt_desenhar_alpha(t,x-t.w*.5f,y-t.h*.5f,a);
}
// O caminho até a borda: zero no miolo, um na beirada da tela.
static float bcBorda(float dx) {
  float t=anim_clamp((fabsf(dx)/(NV_TELA_W*.5f)-.36f)/.60f,0,1);
  return t*t*(3-2*t);
}
static void bcBolha(int l,int c) {
  int sel=!l && !c, trilha=bcTrilha(l), col=bc.col+c, simples=gfx_efeitos_minimos();
  BcFilme *f=bcFilme(trilha,col);
  float u=bcEscala(), y=bcY(l), semMov=ajustes_animacoes_reduzidas();
  float dx=(c+((trilha&1)-(bc.linha&1))*.5f+bc.deslize)*BC_VAO*u;
  float dist=sqrtf(dx*dx+(y-bcY(0))*(y-bcY(0)))/(BC_VAO*u);
  // Abre do centro para fora, um anel depois do outro.
  float ent=anim_suave(anim_clamp(bc.entrada*2.4f-dist*.22f,0,1));
  float borda=anim_clamp(fabsf(dx)/(NV_TELA_W*.5f),0,1.2f), b=bcBorda(dx), d, a, x;
  GfxRect r; GLuint tex; const char *arte;
  if(ent<=.004f) return;
  // O filme em foco afasta de leve os vizinhos, como uma lente.
  if(!sel && dist<2.2f) { float s=.045f*bc.tamanho*(1-dist/2.2f)/fmaxf(dist,.2f); dx+=dx*s; y+=(y-bcY(0))*s; }
  if(!sel && bc.tempo>0 && !semMov) {
    dx+=u*8*sinf(.7f*bc.tempo+trilha*1.5f+col*.35f);
    y+=u*6*sinf(.9f*bc.tempo+.7f*col+trilha);
  }
  x=NV_TELA_W*.5f+dx;
  d=(sel?221+49*bc.tamanho:232-34*borda*borda)*u*(.72f+.28f*ent);
  a=ent*(sel?1:.97f-.05f*abs(l)-.20f*borda*borda);
  if(!f) {
    // Vaga à espera da rede: vidro vazio respirando.
    if(bcAcabou()) return;
    r=bcCirculo(x,y,d*.94f);
    if(r.x+r.w<0 || r.x>NV_TELA_W || r.y+r.h<0 || r.y>NV_TELA_H) return;
    a*=.5f+.22f*sinf(3.1f*bc.tempo-dist*.9f);
    gfx_cor(r,.5f,.42f,.54f,.82f,.13f*a);
    gfx_anel(r,.5f,1.5f*u,.86f,.92f,1,.26f*a*(1-b));
    return;
  }
  r=bcCirculo(x,y,d);
  if(r.x+r.w<0 || r.x>NV_TELA_W || r.y+r.h<0 || r.y>NV_TELA_H) return;
  arte=f->capa;
  tex=*arte?tex_obter_larg_qualquer(arte,320):0;
  if(!tex && f->cena[0] && !*arte) tex=tex_obter_larg_qualquer(arte=f->cena,384);
  if(tex) f->vida=semMov?1:fminf(1,f->vida+.075f);
  if(sel) {
    bcPublicar(r,0);
    if(!simples) {
      GfxRect halo=bcCirculo(x,y,470*u);
      gfx_luz_canto(halo,0,235*u,235*u,235*u,.59f,.79f,1,(.26f+.16f*bc.tamanho)*ent);
    }
  }
  if(!tex || f->vida<1) gfx_cor(r,.5f,.12f,.16f,.24f,.92f*a*(1-b*.6f));
  if(tex) {
    float v=anim_suave(f->vida);
    GfxRect t=bcCirculo(x,y,d*(.86f+.14f*v));
    gfx_tex_aspect_atual=tex_aspecto(arte);
    gfx_rect(t,tex,GFX_AVATAR,simples||sel?0:b,0,.10f,0,1,1,1,a*v);
    gfx_tex_aspect_atual=0;
  } else bcTexto(TXT_CAPTION,f->titulo,x,y,d*.86f,0,a*(1-b));
  if(!simples) {
    // O brilho do vidro some junto com a nitidez.
    float n=(1-b)*a;
    if(n>.03f) {
      gfx_luz_canto(r,.5f,d*.26f,0,d*.73f,.90f,.95f,1,(sel?.18f:.105f)*n);
      gfx_anel(r,.5f,1.8f*u,.92f,.95f,1,(sel?.72f:.31f)*n);
    }
  }
  if(sel) {
    gfx_anel_fora(r,.5f,2*u,8*u,.035f,.065f,.12f,ent);
    gfx_anel_fora(r,.5f,5*u,5*u,.91f,.97f,1,ent);
    if(bc.abrindo>0) {
      GfxRect g={r.x-22*u,r.y-22*u,r.w+44*u,r.h+44*u};
      gfx_arco(g,5*u,fmodf(bc.abrindo*.9f,1),.28f,.63f,.89f,.85f,1);
    }
  }
  ponteiro_alvo(r.x,r.y,r.w,r.h,NULL,bcToque,col,l);
}
#ifdef NV_TOUCH_UI
static int bcArrastar(const PonteiroRolagem *e) {
  if(!bc.ativo || bc.n<2) return 0;
  if(e->fase==PONT_ROL_INICIO) {bc.toque=0; return 1;}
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
static void bcLuz(GfxRect tela) {
  // A sala muda de cor com o filme: a cena dele, borrada, atrás de tudo.
  int i=bcQual(bc.linha,bc.col);
  if(gfx_efeitos_minimos() || i<0) return;
  if(i!=bc.luzB && bc.tamanho>.9f && (bc.luz>=1 || bc.luzB<0)) { bc.luzA=bc.luzB; bc.luzB=i; bc.luz=0; }
  for(int q=0;q<2;q++) {
    int k=q?bc.luzB:bc.luzA;
    const BcFilme *f=k>=0 && k<bc.n?&bcLista[k]:NULL;
    const char *arte=f?(f->cena[0]?f->cena:f->capa):NULL;
    GLuint t=arte && *arte?tex_obter_larg_qualquer(arte,320):0;
    if(t) t=gfx_desfocado(t,arte);
    if(q && t) bc.luz=ajustes_animacoes_reduzidas()?1:fminf(1,bc.luz+.03f);
    if(t) gfx_rect(tela,t,GFX_SNAP,.70f,2,0,0,.028f,.041f,.081f,q?anim_suave(bc.luz):1);
  }
}
static void bcDesenhar(void) {
  bcSincronizar();
  float w=NV_TELA_W,h=NV_TELA_H,u=bcEscala();
  GfxRect tela={0,0,w,h};
  gfx_cor(tela,0,.028f,.041f,.081f,1);
  if(!gfx_efeitos_minimos()) {
    gfx_luz_canto(tela,0,w*.23f,h*.27f,w*.65f,.27f,.33f,.59f,.48f);
    gfx_luz_canto(tela,0,w*.87f,h*.48f,w*.59f,.47f,.29f,.38f,.35f);
  }
  if(!bc.ativo) return;
  bcDistribuir();
  bcLuz(tela);
#ifdef NV_TOUCH_UI
  ponteiro_rolagem(bcArrastar);
#endif
  const BcFilme *f=bcAtual();
  if(!f && (bc.secou || bc.erros>=2)) {
    bcTexto(TXT_TITULO3,"Nenhum filme disponível",w*.5f,h*.46f,.90f*w,0,1);
    bcTexto(TXT_BODY,bc.erros?"Sem resposta do catálogo. Tentando de novo.":"Voltar para o início",w*.5f,h*.56f,.85f*w,1,1);
    return;
  }
  int a=bcAlcance();
  // De fora para dentro: quem está no centro fica por cima.
  for(int l=2;l>=0;l--) for(int c=a;c>=0;c--) {
    if(!l && !c) continue;
    bcBolha(l,c); if(c) bcBolha(l,-c);
    if(l) { bcBolha(-l,c); if(c) bcBolha(-l,-c); }
  }
  bcBolha(0,0);
  // As laterais mergulham no fundo, junto com o desfoque de cada filme.
  if(!gfx_efeitos_minimos()) for(int lado=0;lado<2;lado++)
    gfx_luz_canto(tela,0,lado?w+h*.18f:-h*.18f,h*.5f,h*.80f,.028f,.041f,.081f,.88f);
  if(!f) { bcTexto(TXT_BODY,"Buscando filmes",w*.5f,h*.90f,.8f*w,1,.9f); return; }
  char info[512]; char ano[96];
  snprintf(ano,sizeof ano,"%s",f->meta);
  snprintf(info,sizeof info,"%s%s%s",ano,ano[0] && f->genero[0]?"   ·   ":"",f->genero);
  float medida=fmaxf(txt_largura(TXT_TITULO3,f->titulo),txt_largura(TXT_BODY,info));
  float largura=fminf(w*.9f,anim_clamp(medida+124*u,610*u,1020*u)), alt=fmaxf(130*u,112);
  float cy=fminf(h-alt*.5f-42*u,h*.49f+404*u), ta=anim_clamp(bc.tamanho*1.15f,0,1)*anim_suave(bc.entrada);
  GfxRect base={(w-largura)/2,cy-alt/2,largura,alt};
  int vidro=ajustes_vidro() && !gfx_efeitos_minimos();
  float pa=anim_suave(anim_clamp(bc.entrada*1.6f-.3f,0,1));
  if(vidro) gfx_vidro_material(base,.36f,.90f,pa);
  gfx_cor(base,.36f,.058f,.081f,.145f,(vidro?.61f:.97f)*pa);
  if(vidro) gfx_luz_canto(base,.36f,largura*.25f,0,largura*.66f,.65f,.77f,.97f,.21f*pa);
  gfx_anel(base,.36f,1.7f,.84f,.9f,1,.41f*pa);
  bcTexto(TXT_TITULO3,f->titulo,w*.5f,cy-alt*.15f+(1-ta)*7*u,largura-86*u,0,ta);
  bcTexto(TXT_BODY,bc.abrindo>0?"Abrindo":bc.limite>.01f && !bcAcabou()?"Buscando mais filmes":info[0]?info:"Filme",
          w*.5f,cy+alt*.21f+(1-ta)*5*u,largura-96*u,1,ta);
  if(w>1550*u && h>=800) {
    for(int lado=-1;lado<=1;lado+=2) {
      float cx=w*.5f+lado*(w*.5f-234*u);
      GfxRect tecla={cx-146*u,cy-32*u,292*u,64*u};
      if(vidro) gfx_vidro_material(tecla,.5f,.85f,pa);
      gfx_cor(tecla,.5f,.044f,.064f,.115f,(vidro?.57f:.93f)*pa);
      gfx_anel(tecla,.5f,1.4f,.82f,.89f,1,.32f*pa);
      bcTexto(TXT_BODY,lado<0?"OK   Ver detalhes":"Voltar   Início",cx,cy,252*u,0,pa);
    }
  }
}
