// Mosaico • um mural sem fim de filmes e séries. Começa pelo que a Home já
// publicou e segue pelo catálogo amplo do TMDB, página por página, conforme a
// pessoa anda para os lados. Cada coluna recebe títulos próprios nas duas
// direções: nenhum volta, porque nada dá a volta. No alto, a barra escolhe a
// categoria e o tipo. Reentrar pelo menu sorteia outra sequência.
//
// O custo por quadro é fixo e pequeno, seja qual for o tamanho do mural: o
// fundo é uma imagem pronta, cada bolha é um quad só, e a arte é pedida do
// centro para fora, poucas por vez, para o que está na tela chegar primeiro.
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
  GLuint tex; unsigned quadro; short falta;     // arte deste quadro; há quanto falta
  char serie;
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
  int luzA, luzB; float luz, parado;
  int passo; float rumo;
  // A barra: 0 = foco no mural, 1 = linha do tipo, 2 = linha das categorias.
  int tema, barra, fTipo, fTema;
  float abre, vAbre, rol, vRol;
} bc;
static struct { int lido, tipo; } bcGosto;   // tipo: 0 tudo, 1 filmes, 2 séries
int ajustes_mosaico_desfoque(void);
void ajustes_definir_mosaico_desfoque(int ligado);
static unsigned bcQuadro;
// Aparelho que não acompanha: se a média dos quadros passa de 24 ms por um
// tempo, o Mosaico troca o vidro por painéis lisos e tira halos e brilhos.
static int bcLeve,bcLentos,bcPasso=1;        // bcPasso: o quadro em sessenta avos de segundo
static void bcRitmo(float dt) {
  static float media=.016f;
  if(dt<=0 || dt>.25f) return;            // parada do sistema não conta
  media+=(dt-media)*.08f;
  if(media>.024f) { if(!bcLeve && ++bcLentos>45) { bcLeve=1; printf("[mosaico] modo leve: %.0f ms por quadro\n",media*1000); fflush(stdout); } }
  else bcLentos=0;
}
static int bcSimples(void) { return bcLeve || gfx_efeitos_minimos(); }
static BcFilme *bcLista;
static int bcCap, bcColuna[2][BC_COLUNAS];
static unsigned bcTabela[BC_CHAVES];
static unsigned bcSorteio;

// As categorias. Cada uma diz como o TMDB a encontra entre filmes e entre
// séries; NULL = não existe naquele tipo. Em séries o TMDB não tem Terror,
// Suspense nem Romance: vêm por palavra-chave ou pelo gênero vizinho.
// `raro` afrouxa o mínimo de votos onde o acervo é menor.
static const struct { const char *nome,*filme,*serie; int raro; } BC_TEMA[] = {
  {"Ação",        "\"withGenres\":\"28\"",   "\"withGenres\":\"10759\"",0},
  {"Aventura",    "\"withGenres\":\"12\"",   "\"withGenres\":\"10759\"",0},
  {"Comédia",     "\"withGenres\":\"35\"",   "\"withGenres\":\"35\",\"withoutGenres\":\"10767,10763\"",0},
  {"Terror",      "\"withGenres\":\"27\"",   "\"withKeywords\":\"315058|12377\",\"withoutGenres\":\"16,10751,10762\"",0},
  {"Suspense",    "\"withGenres\":\"53\"",   "\"withGenres\":\"9648|80\",\"withoutGenres\":\"16,99\"",0},
  {"Drama",       "\"withGenres\":\"18\"",   "\"withGenres\":\"18\",\"withoutGenres\":\"10766\"",0},
  {"Romance",     "\"withGenres\":\"10749\"","\"withKeywords\":\"9840\"",1},
  {"Dorama",      "\"withGenres\":\"18|10749\",\"withOriginCountry\":\"KR\",\"withoutGenres\":\"16\"",
                  "\"withGenres\":\"18\",\"withOriginCountry\":\"KR|JP|CN|TW|TH\",\"withoutGenres\":\"16,10764,10767\"",1},
  {"Anime",       "\"withGenres\":\"16\",\"withOriginalLanguage\":\"ja\"","\"withGenres\":\"16\",\"withOriginalLanguage\":\"ja\"",1},
  {"Infantil",    "\"withGenres\":\"16,10751\"","\"withGenres\":\"10762\"",1},
  {"Família",     "\"withGenres\":\"10751\"","\"withGenres\":\"10751\"",1},
  {"Animação",    "\"withGenres\":\"16\"",   "\"withGenres\":\"16\"",0},
  {"Ficção científica","\"withGenres\":\"878\"","\"withGenres\":\"10765\"",0},
  {"Fantasia",    "\"withGenres\":\"14\"",   "\"withGenres\":\"10765\"",0},
  {"Crime",       "\"withGenres\":\"80\"",   "\"withGenres\":\"80\"",0},
  {"Mistério",    "\"withGenres\":\"9648\"", "\"withGenres\":\"9648\"",0},
  {"Guerra",      "\"withGenres\":\"10752\"","\"withGenres\":\"10768\"",1},
  {"História",    "\"withGenres\":\"36\"",   NULL,0},
  {"Documentário","\"withGenres\":\"99\"",   "\"withGenres\":\"99\"",1},
  {"Nacional",    "\"withOriginCountry\":\"BR\"","\"withOriginCountry\":\"BR\",\"withoutGenres\":\"10763,10767\"",1},
  {"Novelas",     NULL,"\"withGenres\":\"10766\"",1},
  {"Reality",     NULL,"\"withGenres\":\"10764\"",1},
  {"Música",      "\"withGenres\":\"10402\"",NULL,0},
  {"Faroeste",    "\"withGenres\":\"37\"",   "\"withGenres\":\"37\"",1} };
static const struct { const char *de,*ate; int votos; } BC_EPOCA[] = {
  {"2023-01-01","",25},{"2016-01-01","2022-12-31",60},{"2008-01-01","2015-12-31",60},
  {"2000-01-01","2007-12-31",50},{"1990-01-01","1999-12-31",40},{"1975-01-01","1989-12-31",30},
  {"1920-01-01","1974-12-31",25} };
#define BC_NTEMA ((int)(sizeof BC_TEMA/sizeof *BC_TEMA))
#define BC_NEPO ((int)(sizeof BC_EPOCA/sizeof *BC_EPOCA))
// Uma lista por categoria, tipo e época, e no fim duas do que está em alta.
#define BC_ALTA (BC_NTEMA*2*BC_NEPO)
#define BC_FONTES (BC_ALTA+2)
static short bcPagina[BC_FONTES];    // próxima página; -1 = a lista acabou
static int bcFonteSerie(int k) { return k>=BC_ALTA?k-BC_ALTA:(k/BC_NEPO)&1; }
static int bcFonteTema(int k) { return k>=BC_ALTA?-1:k/(2*BC_NEPO); }
static int bcTemaVale(int t,int tipo) {
  return t<0 || (tipo==1?BC_TEMA[t].filme!=NULL:tipo==2?BC_TEMA[t].serie!=NULL:1);
}
static int bcFonteVale(int k) {
  int serie=bcFonteSerie(k),t=bcFonteTema(k);
  if(bcPagina[k]<=0 || (bcGosto.tipo && bcGosto.tipo!=1+serie)) return 0;
  if(t>=0 && !(serie?BC_TEMA[t].serie:BC_TEMA[t].filme)) return 0;
  return bc.tema<0 || t==bc.tema;
}
// O tipo fica guardado neste aparelho; o desfoque das bordas mora nos Ajustes.
static void bcLerGosto(void) {
  char cam[512]; FILE *f;
  if(bcGosto.lido) return;
  bcGosto.lido=1;
  if(!dados_caminho(cam,sizeof cam,"mosaico.txt") || !(f=fopen(cam,"r"))) return;
  if(fscanf(f,"tipo=%d",&bcGosto.tipo)!=1) bcGosto.tipo=0;
  if(bcGosto.tipo<0 || bcGosto.tipo>2) bcGosto.tipo=0;
  fclose(f);
}
static void bcGuardarGosto(void) {
  char cam[512]; FILE *f;
  if(!dados_caminho(cam,sizeof cam,"mosaico.txt") || !(f=fopen(cam,"w"))) return;
  fprintf(f,"tipo=%d\n",bcGosto.tipo);
  fclose(f);
}

static unsigned bcMistura(unsigned x) {
  x ^= x >> 16; x *= 0x7feb352du; x ^= x >> 15; x *= 0x846ca68bu;
  return x ^ (x >> 16);
}
static void bcSoltar(void) {
  for(int i=0;i<bc.n;i++) free(bcLista[i].id);
  free(bcLista); bcLista=NULL; bcCap=0; bc.n=0;
}
static GfxMini bcSala; static unsigned bcSalaChave;   // o fundo pronto
void bc_mosaico(int ativo) {
  if (!!ativo == bc.ativo) { if(ativo) bc.barra=2; return; }
  bcLerGosto();
  bcSoltar();
  memset(&bc,0,sizeof bc);
  memset(bcTabela,0,sizeof bcTabela);
  for(int i=0;i<BC_FONTES;i++) bcPagina[i]=1;
  bc.ativo=!!ativo; bc.fonte=-1; bc.luzA=bc.luzB=-1; bc.luz=1; bc.tema=-1; bc.barra=2;
  if(!ativo) { gfx_mini_liberar(&bcSala); bcSalaChave=0; gfx_vidro_fundo_passo(-1); }
  bc.sessao=perfis_sessao_geracao();
  bc.semente=bcMistura(SDL_GetTicks()+(++bcSorteio)*2654435761u);
  temAncoraFoco=temItemFoco=temCartaoFoco=0;
}
int bc_mosaico_ativo(void) { return bc.ativo; }
// Outra categoria ou outro tipo: o mural começa de novo, a barra fica.
static void bcFiltrar(int tema,int tipo) {
  int barra=bc.barra,passo=bc.passo; float abre=bc.abre,vAbre=bc.vAbre,rol=bc.rol,vRol=bc.vRol,tempo=bc.tempo;
  if(!bcTemaVale(tema,tipo)) tema=-1;
  if(tema==bc.tema && tipo==bcGosto.tipo) return;
  if(tipo!=bcGosto.tipo) { bcGosto.tipo=tipo; bcGuardarGosto(); }
  bc.ativo=0; bc_mosaico(1);
  bc.tema=tema; bc.barra=barra; bc.passo=passo; bc.fTema=tema+1; bc.fTipo=tipo;
  bc.abre=abre; bc.vAbre=vAbre; bc.rol=rol; bc.vRol=vRol; bc.tempo=tempo;
}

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
  // Filme e série têm numerações separadas: o mesmo número pode ser outro título.
  unsigned serie=strcmp(ci->tipo,"movie")?0x2f6b43a9u:0;
  h[n++]=bcHash(2166136261u^serie,ci->imdb);
  if(tmdb>0) h[n++]=bcMistura((unsigned)tmdb)^0x51ed270bu^serie;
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
    if(letras) h[n++]=(bcMistura(t)+(unsigned)ano*7919u)^serie;
  }
  for(int i=0;i<n;i++) if(bcMarcar(h[i],0)) return 0;
  for(int i=0;i<n;i++) bcMarcar(h[i],1);
  return 1;
}
static int bcGuardar(const CatItem *ci,const char *genero) {
  const char *capa,*v[6]; size_t t[6],soma=0; char *b; BcFilme *f;
  int serie=!strcmp(ci->tipo,"series");
  if(bc.n>=BC_MAX || !ci->imdb[0] || !ci->titulo[0] || (!serie && strcmp(ci->tipo,"movie")) || filmeVistoOculto(ci)) return 0;
  if(bcGosto.tipo && bcGosto.tipo!=1+serie) return 0;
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
  f->serie=(char)serie;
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
  if(bc.tema>=0) return;            // a categoria vem inteira do catálogo do TMDB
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
  // As primeiras páginas de "Tudo" vêm do que está em alta; depois, sorteio. Uma
  // lista que não respondeu fica para depois: a rede guarda a falha por um tempo.
  if(!bc.erros && bc.tema<0) {
    int a=BC_ALTA+(bcPagina[BC_ALTA+1]<bcPagina[BC_ALTA] || bcGosto.tipo==2);
    if(bcFonteVale(a) && bcPagina[a]<=3) k=a;
  }
  for(int t=0;k<0 && t<BC_FONTES;t++) {
    unsigned x=bcMistura(bc.semente+(++bc.volta)*2654435761u);
    int g=bc.tema>=0?bc.tema:(int)(x%(unsigned)BC_NTEMA), a=(int)((x>>8)%(unsigned)BC_NEPO), b=(int)((x>>16)%(unsigned)BC_NEPO);
    int serie=bcGosto.tipo?bcGosto.tipo-1:(int)(bc.volta&1);
    int c=(g*2+serie)*BC_NEPO+(a<b?a:b);       // o menor de dois dados: puxa para o recente
    if(bcFonteVale(c)) k=c;
  }
  if(k<0) for(int i=0;i<BC_FONTES;i++) if(bcFonteVale(i)) { k=i; break; }
  if(k<0) { bc.secou=1; return; }
  bc.fonte=k;
  memset(&s,0,sizeof s);
  { int serie=bcFonteSerie(k), t=bcFonteTema(k), u;
    snprintf(s.prov,sizeof s.prov,"tmdb");
    snprintf(s.midia,sizeof s.midia,"%s",serie?"TV":"MOVIE");
    snprintf(s.ordenar,sizeof s.ordenar,"popularity.desc");
    // "bc" só diferencia uma página da outra para o carregador, que reaproveita
    // a lista quando a fonte é idêntica; o TMDB nunca recebe esse campo.
    if(t<0) snprintf(s.filtros,sizeof s.filtros,"{%s\"voteCountGte\":80,\"bc\":%d}",serie?"\"withoutGenres\":\"10763,10767,10766\",":"",bcPagina[k]);
    else {
      int e=k%BC_NEPO, votos=BC_EPOCA[e].votos/((BC_TEMA[t].raro?4:1)*(serie?3:1));
      u=snprintf(s.filtros,sizeof s.filtros,"{%s,\"voteCountGte\":%d,\"releaseDateGte\":\"%s\"",
                 serie?BC_TEMA[t].serie:BC_TEMA[t].filme,votos<3?3:votos,BC_EPOCA[e].de);
      if(BC_EPOCA[e].ate[0]) u+=snprintf(s.filtros+u,sizeof s.filtros-(size_t)u,",\"releaseDateLte\":\"%s\"",BC_EPOCA[e].ate);
      snprintf(s.filtros+u,sizeof s.filtros-(size_t)u,",\"bc\":%d}",bcPagina[k]);
    } }
  desc_vertudo_fonte_desde(&s,bcPagina[k]);
  bc.pedido=1;
}
void negcache_nota(const char *url,int curl,int http,long agora);
static void bcReceber(void) {
  static CatItem it;
  int n=desc_vertudo_n(),de=bc.n,k=bc.fonte;
  bc.pedido=0;
  if(desc_vertudo_erro() || (!n && !desc_vertudo_fim())) {
    // Um tempo esgotado faz a rede evitar o TMDB por 30 s, dobrando até 10 min.
    // Aqui há alguém esperando na tela: a próxima tentativa vai de verdade.
    negcache_nota("https://api.themoviedb.org/3/discover",0,200,(long)time(NULL));
    bc.erros++; bc.espera=bc.erros<2?.6f:BC_DESCANSO; printf("[mosaico] fonte %d sem resposta (erro %d)\n",k,desc_vertudo_erro()); fflush(stdout); return; }
  for(int i=0;i<n;i++) if(desc_vertudo_item(i,&it))
    bcGuardar(&it,bcFonteTema(k)<0?"Em alta":BC_TEMA[bcFonteTema(k)].nome);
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
static float bcY(int l) { return NV_TELA_H*.49f+(62*bc.abre+(l+bc.subida)*245)*bcEscala(); }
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
  return ci && !strcmp(ci->tipo,f->serie?"series":"movie") && !strcmp(ci->imdb,f->id) ? achado : -1;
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
    desc_pedir_titulo_semente("",f->tmdb,f->serie?"series":"movie",f->titulo,f->meta,f->capa);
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
  bc.col=c; bc.linha=nova; bc.tamanho=0; bc.parado=0; bc.abrindo=0;
  if(col) bc.rumo=(float)col;
  if(ajustes_animacoes_reduzidas()) {bc.subida=bc.deslize=bc.vSubida=bc.vDeslize=0; bc.tamanho=1;}
  bcDistribuir();
}
static void bcToque(int col,int l) {
  int t=bcTrilha(l);
  if(!bc.ativo || !bcFilme(t,col)) return;
  if(bc.barra) { bc.barra=0; return; }
  bc.col=col; bc.linha=t; bc.subida=bc.deslize=bc.vSubida=bc.vDeslize=0; bc.abrindo=0;
  bcConfirmar();
}
// --- a barra -----------------------------------------------------------------
static const char *const BC_TIPO[] = {"Filmes e séries","Só filmes","Só séries"};
static void bcBarraFoco(int linha) {
  bc.barra=linha; bc.ok=0;
  if(linha==1) bc.fTipo=bcGosto.tipo;
  if(linha==2) bc.fTema=bc.tema+1;
}
static void bcBarraOk(void) {
  if(bc.barra==1) {
    if(bc.fTipo<3) bcFiltrar(bc.tema,bc.fTipo);
    else ajustes_definir_mosaico_desfoque(!ajustes_mosaico_desfoque());
  } else {
    // A categoria entrega o mural: o foco desce para ele.
    bcFiltrar(bc.fTema-1,bcGosto.tipo); bc.barra=0;
  }
}
static void bcBarraAndar(int d) {
  if(bc.barra==1) { int v=bc.fTipo+d; if(v>=0 && v<=3) bc.fTipo=v; return; }
  for(int v=bc.fTema+d;v>=0 && v<=BC_NTEMA;v+=d) if(bcTemaVale(v-1,bcGosto.tipo)) { bc.fTema=v; return; }
}
static void bcToqueBarra(int linha,int i) {
  if(!bc.ativo) return;
  if(!linha) { bcBarraFoco(2); return; }
  bc.barra=linha; if(linha==1) bc.fTipo=i; else bc.fTema=i;
  bcBarraOk();
}
static void bcEvento(const SDL_Event *e) {
  if(e->type!=SDL_KEYDOWN && e->type!=SDL_KEYUP) return;
  bcSincronizar();
  if(!bc.ativo) return;
  bcDistribuir();
  SDL_Keycode k=e->key.keysym.sym;
  int ok=k==SDLK_RETURN||k==SDLK_KP_ENTER||k==SDLK_SPACE;
  if(e->type==SDL_KEYUP) {
    if(ok && bc.ok) { bc.ok=0; if(bc.barra) bcBarraOk(); else bcConfirmar(); }
    return;
  }
  if(ok) {if(!e->key.repeat) bc.ok=1; return;}
  bc.ok=0;
  if(k==SDLK_ESCAPE || k==SDLK_AC_BACK || k==SDLK_BACKSPACE || k==SDLK_DELETE) {
    if(bc.barra) bc_mosaico(0); else bcBarraFoco(2);
    return;
  }
  if(bc.barra) {
    if(k==SDLK_UP) { if(bc.barra==2) bcBarraFoco(1); else pedidoMenu=1; }
    else if(k==SDLK_DOWN) bcBarraFoco(bc.barra==1?2:0);
    else if(k==SDLK_LEFT || k==SDLK_RIGHT) bcBarraAndar(k==SDLK_LEFT?-1:1);
    return;
  }
  if(k==SDLK_UP && !bc.linha) { bcBarraFoco(2); return; }
  if(k==SDLK_UP || k==SDLK_DOWN) bcMover(k==SDLK_UP?-1:1,0);
  else if(k==SDLK_LEFT || k==SDLK_RIGHT) bcMover(0,k==SDLK_LEFT?-1:1);
}
static void bcAtualizar(float dt) {
  int semMov=ajustes_animacoes_reduzidas();
  bcSincronizar();
  if(!bc.ativo) return;
  bcRitmo(dt); bcPasso=1+(int)(fminf(dt,.25f)*60);
  bcBuscar(dt);
  bcDistribuir();
  if(!semMov && !bcSimples()) bc.tempo=fmodf(bc.tempo+dt,62.831853f);
  if(semMov) { bc.deslize=bc.subida=0; bc.entrada=bc.tamanho=1; }
  else {
    bc.deslize=anim_mola2(&bc.vDeslize,bc.deslize,0,dt,17);
    bc.subida=anim_mola2(&bc.vSubida,bc.subida,0,dt,17);
    bc.tamanho=anim_mola(bc.tamanho,1,dt,14);
    bc.entrada=fminf(1,bc.entrada+dt*1.25f);
  }
  if(semMov) bc.abre=bc.barra?1:0;
  else bc.abre=anim_mola2(&bc.vAbre,bc.abre,bc.barra?1:0,dt,15);
  bc.parado+=dt;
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
static const char *bcArte(const BcFilme *f) { return *f->capa?f->capa:f->cena; }
// Pede a arte do centro para fora, com vantagem para o lado do movimento, e no
// máximo oito capas em falta por vez. O que já saiu da tela não fura a fila.
#define BC_FALTAM 8
static void bcArtes(void) {
  struct { BcFilme *f; float peso; } v[160]; int n=0, faltam=0, a=bcAlcance();
  bcQuadro++;
  for(int l=-2;l<=2;l++) for(int c=-a-3;c<=a+3 && n<160;c++) {
    int fora=abs(c)>a, k; float p; BcFilme *f;
    if(fora && (c>0)!=(bc.rumo>=0)) continue;
    if(!(f=bcFilme(bcTrilha(l),bc.col+c)) || f->quadro==bcQuadro) continue;
    f->quadro=bcQuadro; f->tex=0;
    p=fabsf((float)c)*(c*bc.rumo>0?.75f:1)+abs(l)*.9f+(fora?6:0);
    for(k=n++;k>0 && v[k-1].peso>p;k--) v[k]=v[k-1];
    v[k].f=f; v[k].peso=p;
  }
  for(int i=0;i<n;i++) {
    BcFilme *f=v[i].f; const char *arte=bcArte(f);
    if(!*arte) continue;
    tex_pedido_fora(faltam>=BC_FALTAM?2:0);     // 2: só entrega o que já existe
    f->tex=tex_obter_larg_qualquer(arte,240);
    if(f->tex) f->falta=0;
    else { if(f->falta<150) faltam++; if(f->falta<999) f->falta+=(short)bcPasso; }
  }
  tex_pedido_fora(0);
}
static void bcBolha(int l,int c) {
  int sel=!l && !c, foco=sel && !bc.barra, trilha=bcTrilha(l), col=bc.col+c, simples=bcSimples();
  BcFilme *f=bcFilme(trilha,col);
  float u=bcEscala(), y=bcY(l), semMov=ajustes_animacoes_reduzidas();
  float dx=(c+((trilha&1)-(bc.linha&1))*.5f+bc.deslize)*BC_VAO*u;
  float dist=sqrtf(dx*dx+(y-bcY(0))*(y-bcY(0)))/(BC_VAO*u);
  // Abre do centro para fora, um anel depois do outro.
  float ent=anim_suave(anim_clamp(bc.entrada*2.4f-dist*.22f,0,1));
  float borda=anim_clamp(fabsf(dx)/(NV_TELA_W*.5f),0,1.2f), b=bcBorda(dx), d, a, x;
  GfxRect r; GLuint tex; const char *arte;
  float nev=ajustes_mosaico_desfoque()?b:0;
  if(ent<=.004f) return;
  // O filme em foco afasta de leve os vizinhos, como uma lente.
  if(!sel && dist<2.2f) { float s=.045f*bc.tamanho*(1-dist/2.2f)/fmaxf(dist,.2f); dx+=dx*s; y+=(y-bcY(0))*s; }
  if(!sel && bc.tempo>0 && !semMov) {
    dx+=u*8*sinf(.7f*bc.tempo+trilha*1.5f+col*.35f);
    y+=u*6*sinf(.9f*bc.tempo+.7f*col+trilha);
  }
  x=NV_TELA_W*.5f+dx;
  d=(sel?221+49*bc.tamanho:232-34*borda*borda)*u*(.72f+.28f*ent);
  // As laterais mergulham no fundo pela própria bolha: nada é pintado por cima.
  a=ent*(sel?1:(.97f-.05f*abs(l))*(1-(ajustes_mosaico_desfoque()?.72f:.55f)*b));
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
  arte=bcArte(f);
  tex=f->quadro==bcQuadro?f->tex:0;
  if(tex) f->vida=semMov?1:fminf(1,f->vida+.075f);
  if(sel) {
    bcPublicar(r,0);
    if(!simples) {
      GfxRect halo=bcCirculo(x,y,470*u);
      gfx_luz_canto(halo,0,235*u,235*u,235*u,.59f,.79f,1,(.26f+.16f*bc.tamanho)*ent*(1-.6f*bc.abre));
    }
  }
  if(!tex || f->vida<1) gfx_cor(r,.5f,.12f,.16f,.24f,.92f*a*(1-b*.6f));
  if(tex) {
    float v=anim_suave(f->vida), n=simples?0:1-b;
    GfxRect t=bcCirculo(x,y,d*(.86f+.14f*v));
    gfx_tex_aspect_atual=tex_aspecto(arte);
    // Foto, aro, brilho e desfoque numa passada (GFX_AVATAR com uPar.x < 0).
    gfx_rect(t,tex,GFX_AVATAR,sel?0:nev,-1,.10f,0,(sel?.72f:.31f)*n,(sel?.26f:.16f)*n,0,a*v);
    gfx_tex_aspect_atual=0;
  } else if(f->falta>24 && b<.6f) bcTexto(TXT_CAPTION,f->titulo,x,y,d*.86f,0,a*(1-b));
  if(sel) {
    float af=ent*(foco?1:.35f);
    gfx_anel_fora(r,.5f,2*u,8*u,.035f,.065f,.12f,af);
    gfx_anel_fora(r,.5f,5*u,5*u,.91f,.97f,1,af);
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
// A sala muda de cor com o título: a cena dele, borrada, atrás de tudo. Tudo
// isso é pintado numa imagem pequena, só enquanto a cor muda; no quadro comum
// o fundo inteiro é a leitura dessa imagem.
static void bcFundo(GfxRect tela) {
  int i=bcQual(bc.linha,bc.col), simples=gfx_efeitos_minimos();
  GLuint t[2]={0,0}; unsigned h;
  float w=tela.w, a=tela.h;
  if(!simples) {
    if(i>=0 && i!=bc.luzB && bc.parado>.30f && (bc.luz>=1 || bc.luzB<0)) { bc.luzA=bc.luzB; bc.luzB=i; bc.luz=0; }
    for(int q=bc.luz>=1;q<2;q++) {
      int k=q?bc.luzB:bc.luzA;
      const BcFilme *f=k>=0 && k<bc.n?&bcLista[k]:NULL;
      const char *arte=f?(f->cena[0]?f->cena:f->capa):NULL;
      GLuint x=arte && *arte?tex_obter_larg_qualquer(arte,240):0;
      t[q]=x?gfx_desfocado(x,arte):0;
    }
    if(t[1] && bc.luz<1) bc.luz=ajustes_animacoes_reduzidas()?1:fminf(1,bc.luz+.04f);
  }
  h=bcMistura(t[1]+(unsigned)(bc.luz*1000)*4099u+(unsigned)w*31u+1u);
  // Arte despejada do cache: a imagem pronta continua valendo.
  if(!bcSala.tex || (h!=bcSalaChave && (t[1] || !bcSalaChave))) {
    if(gfx_mini_alvo(&bcSala,(int)(w/6),(int)(a/6))) {
      gfx_mini_comecar(&bcSala,0,0,1/6.f);
      gfx_cor(tela,0,.028f,.041f,.081f,1);
      if(!simples) {
        gfx_luz_canto(tela,0,w*.23f,a*.27f,w*.65f,.27f,.33f,.59f,.48f);
        gfx_luz_canto(tela,0,w*.87f,a*.48f,w*.59f,.47f,.29f,.38f,.35f);
      }
      for(int q=0;q<2;q++) if(t[q])
        gfx_rect(tela,t[q],GFX_SNAP,.70f,2,0,0,.028f,.041f,.081f,q?anim_suave(bc.luz):1);
      if(!simples) for(int lado=0;lado<2;lado++)
        gfx_luz_canto(tela,0,lado?w+a*.18f:-a*.18f,a*.5f,a*.80f,.028f,.041f,.081f,.80f);
      gfx_mini_terminar();
      // O vidro relê o fundo poucas vezes por troca de cor, e uma no fim.
      if(!bcSalaChave || bc.luz>=1 || (int)(bc.luz*25)%8==0) bc.passo++;
      bcSalaChave=h;
    }
  }
  gfx_vidro_fundo_passo(bc.passo&0xffff);
  if(bcSala.tex) gfx_rect(tela,bcSala.tex,GFX_SNAP,0,1,1,0,0,0,0,1);
  else gfx_cor(tela,0,.028f,.041f,.081f,1);
}
static void bcPainel(GfxRect r,float raio,float a) {
  int vidro=ajustes_vidro() && !bcSimples();
  if(vidro) gfx_vidro_material(r,raio,.90f,a);
  gfx_cor(r,raio,.058f,.081f,.145f,(vidro?.61f:.97f)*a);
  if(vidro) gfx_luz_canto(r,raio,r.w*.25f,0,r.w*.66f,.65f,.77f,.97f,.18f*a);
  gfx_anel(r,raio,1.7f,.84f,.9f,1,.41f*a);
}
// Uma pastilha da barra: em foco fica clara, a escolhida guarda um tom.
static void bcPastilha(GfxRect r,const char *nome,int foco,int escolhida,float a) {
  if(foco) gfx_cor(r,.5f,.93f,.96f,1,.95f*a);
  else if(escolhida) { gfx_cor(r,.5f,.55f,.70f,.95f,.30f*a); gfx_anel(r,.5f,1.5f,.84f,.92f,1,.50f*a); }
  TxtLinha t=foco?txt_linha_corta(TXT_BODY,nome,16,24,42,255,r.w):txt_linha_corta(TXT_BODY,nome,232,238,250,255,r.w);
  txt_desenhar_alpha(t,r.x+(r.w-t.w)*.5f,r.y+(r.h-t.h)*.5f,(foco||escolhida?1:.80f)*a);
}
static void bcBarraDesenhar(void) {
  float w=NV_TELA_W,u=bcEscala(),e=anim_clamp(bc.abre,0,1.06f),ent=anim_suave(anim_clamp(bc.entrada*1.6f,0,1));
  float cheia=anim_clamp(e*1.8f-.8f,0,1), curta=anim_clamp(1-e*2.2f,0,1);
  char resumo[128];
  if(!bc.barra && bc.entrada<=0) ent=1;
  if(bc.abre>.02f) ent=1;
  snprintf(resumo,sizeof resumo,"%s   ·   %s",bc.tema<0?"Todas as categorias":BC_TEMA[bc.tema].nome,BC_TIPO[bcGosto.tipo]);
  float h0=54*u, h1=158*u, w0=txt_largura(TXT_BODY,resumo)+76*u, w1=fminf(w-64*u,1580*u);
  GfxRect r={0,fmaxf(108*u,104),w0+(w1-w0)*e,h0+(h1-h0)*e};
  r.x=(w-r.w)*.5f;
  bcPainel(r,27*u/r.h+(14*u/r.h)*e,ent);
  if(curta>.01f) {
    bcTexto(TXT_BODY,resumo,w*.5f,r.y+r.h*.5f,r.w-40*u,0,curta*ent);
    if(!bc.barra) ponteiro_alvo(r.x,r.y,r.w,r.h,NULL,bcToqueBarra,0,0);
  }
  if(cheia<=.01f) return;
  float ph=56*u, y1=r.y+16*u, y2=r.y+86*u, x, larg[4], soma=0;
  // Em cima: o tipo, e no canto o desfoque das bordas.
  const char *nit=ajustes_mosaico_desfoque()?"Desfoque nas bordas: ligado":"Desfoque nas bordas: desligado";
  for(int i=0;i<4;i++) { larg[i]=txt_largura(TXT_BODY,i<3?BC_TIPO[i]:nit)+56*u; if(i<3) soma+=larg[i]+8*u; }
  x=r.x+20*u;
  gfx_cor((GfxRect){x-4*u,y1-4*u,soma,ph+8*u},.5f,.02f,.03f,.06f,.42f*cheia);
  for(int i=0;i<4;i++) {
    GfxRect p={i<3?x:r.x+r.w-20*u-larg[3],y1,larg[i],ph};
    bcPastilha(p,i<3?BC_TIPO[i]:nit,bc.barra==1 && bc.fTipo==i,i<3?bcGosto.tipo==i:ajustes_mosaico_desfoque(),cheia);
    ponteiro_alvo(p.x,p.y,p.w,p.h,NULL,bcToqueBarra,1,i);
    x+=larg[i]+8*u;
  }
  // Embaixo: as categorias, que correm para o lado e param com a do foco à vista.
  float jan=r.w-40*u, pos=0, fx=0, fw=0, xs[BC_NTEMA+1], ws[BC_NTEMA+1];
  for(int i=0;i<=BC_NTEMA;i++) {
    ws[i]=0;
    if(!bcTemaVale(i-1,bcGosto.tipo)) continue;
    xs[i]=pos; ws[i]=txt_largura(TXT_BODY,i?BC_TEMA[i-1].nome:"Tudo")+52*u;
    if(i==(bc.barra==2?bc.fTema:bc.tema+1)) { fx=pos; fw=ws[i]; }
    pos+=ws[i]+8*u;
  }
  float alvo=anim_clamp(fx+fw*.5f-jan*.5f,0,fmaxf(0,pos-8*u-jan));
  bc.rol=ajustes_animacoes_reduzidas()?alvo:anim_mola2(&bc.vRol,bc.rol,alvo,1/60.f,15);
  gfx_recorte(r.x+20*u,y2-4*u,jan,ph+8*u);
  for(int i=0;i<=BC_NTEMA;i++) {
    if(ws[i]<=0) continue;
    GfxRect p={r.x+20*u+xs[i]-bc.rol,y2,ws[i],ph};
    if(p.x+p.w<r.x || p.x>r.x+r.w) continue;
    bcPastilha(p,i?BC_TEMA[i-1].nome:"Tudo",bc.barra==2 && bc.fTema==i,bc.tema+1==i,cheia);
    ponteiro_alvo(p.x,p.y,p.w,p.h,NULL,bcToqueBarra,2,i);
  }
  gfx_sem_recorte();
}
static void bcDesenhar(void) {
  bcSincronizar();
  float w=NV_TELA_W,h=NV_TELA_H,u=bcEscala();
  GfxRect tela={0,0,w,h};
  if(!bc.ativo) { gfx_cor(tela,0,.028f,.041f,.081f,1); return; }
  bcDistribuir();
  bcArtes();
  bcFundo(tela);
#ifdef NV_TOUCH_UI
  ponteiro_rolagem(bcArrastar);
#endif
  const BcFilme *f=bcAtual();
  if(!f && (bc.secou || bc.erros>=2)) {
    bcTexto(TXT_TITULO3,bc.erros?"O catálogo não respondeu":"Nada nesta categoria",w*.5f,h*.50f,.90f*w,0,1);
    bcTexto(TXT_BODY,bc.erros?"Tentando de novo em instantes.":"Escolha outra categoria ou outro tipo.",w*.5f,h*.60f,.85f*w,1,1);
    bcBarraDesenhar();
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
  bcBarraDesenhar();
  if(!f) { bcTexto(TXT_BODY,"Buscando títulos",w*.5f,h*.90f,.8f*w,1,.9f); return; }
  char info[512]; char ano[96];
  snprintf(ano,sizeof ano,"%s",f->meta);
  snprintf(info,sizeof info,"%s%s%s%s%s",f->serie?"Série":"Filme",ano[0]?"   ·   ":"",ano,f->genero[0]?"   ·   ":"",f->genero);
  float medida=fmaxf(txt_largura(TXT_TITULO3,f->titulo),txt_largura(TXT_BODY,info));
  float largura=fminf(w*.9f,anim_clamp(medida+124*u,610*u,1020*u)), alt=fmaxf(130*u,112);
  float cy=fminf(h-alt*.5f-42*u,h*.49f+404*u), ta=anim_clamp(bc.tamanho*1.15f,0,1)*anim_suave(bc.entrada);
  GfxRect base={(w-largura)/2,cy-alt/2,largura,alt};
  int vidro=ajustes_vidro() && !bcSimples();
  float pa=anim_suave(anim_clamp(bc.entrada*1.6f-.3f,0,1));
  bcPainel(base,.36f,pa);
  if(ta>.03f) {
    bcTexto(TXT_TITULO3,f->titulo,w*.5f,cy-alt*.15f+(1-ta)*7*u,largura-86*u,0,ta);
    bcTexto(TXT_BODY,bc.abrindo>0?"Abrindo":bc.limite>.01f && !bcAcabou()?"Buscando mais títulos":info,
            w*.5f,cy+alt*.21f+(1-ta)*5*u,largura-96*u,1,ta);
  }
  if(w>1550*u && h>=800) {
    for(int lado=-1;lado<=1;lado+=2) {
      float cx=w*.5f+lado*(w*.5f-234*u);
      GfxRect tecla={cx-146*u,cy-32*u,292*u,64*u};
      if(vidro) gfx_vidro_material(tecla,.5f,.85f,pa);
      gfx_cor(tecla,.5f,.044f,.064f,.115f,(vidro?.57f:.93f)*pa);
      gfx_anel(tecla,.5f,1.4f,.82f,.89f,1,.32f*pa);
      bcTexto(TXT_BODY,lado<0?(bc.barra?"OK   Escolher":"OK   Ver detalhes"):bc.barra?"Voltar   Início":"Voltar   Categorias",cx,cy,252*u,0,pa);
    }
  }
}
