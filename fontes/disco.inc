// O MENU EM DISCO: a segunda forma do menu de segurar OK (Ajustes > Ao segurar
// OK). Uma cápsula nasce no título e vira uma bolha de vidro com gomos em volta;
// o gomo em foco cresce e escurece, empurrando os outros, e o OK abre as opções
// dele num segundo anel. Categorias abre a roleta inteira em volta do disco, que
// gira até o gomo ficar no alto.
// As ações, a ficha pedida e a espera são as do menu flutuante (fl).
void bc_fundo_ler(GfxRect r);
void bc_bolha(GfxRect r,const float cor[4],float a);
float ajustes_vidro_opacidade(void);
void bc_gomo(float cx,float cy,float r0,float r1,float ang,float meia,float canto,const float cor[4],float iris,float a);
static const int DI_ORDEM[FL_N]={FL_VER,FL_LISTA,FL_NOTA,FL_VISTO,FL_SORTEAR,FL_CATEGORIAS,FL_MAIS};

static int diN(void) { return fl.daHome?FL_N:FL_N-1; }
static int diIndice(int acao) { for(int i=0;i<FL_N;i++) if(DI_ORDEM[i]==acao) return i; return 0; }
static float diNatural(int i) { return i*6.2831853f/diN(); }
static int diSubN(int acao) { return acao==FL_VER?2:acao==FL_SORTEAR?3:acao==FL_CATEGORIAS?rt.n:0; }
static int diRoleta(void) { return di.sub && fl.foco==FL_CATEGORIAS; }
static int diTema(void) { return rt.lista[((di.foco%rt.n)+rt.n)%rt.n]-1; }
static const char *diSubNome(int acao,int k) {
  if(acao==FL_VER) return k?"Abrir ficha":flRotulo(FL_VER);
  if(acao==FL_SORTEAR) return BC_TIPO[k];
  k=rt.lista[((k%rt.n)+rt.n)%rt.n]; return k?BC_TEMA[k-1].nome:"Tudo";
}
static void diZerar(void) { memset(&di,0,sizeof di); di.visto=-1; di.dono=-1; di.lado=1; bcLerGosto(); rt.tipo=bcGosto.tipo; rtLista(flTema()); }
static void diAbrir(void) {
  if(!diSubN(fl.foco)) return;
  if(fl.foco==FL_CATEGORIAS) { rt.tipo=bcGosto.tipo; rtLista(flTema()); }
  di.sub=1; di.nivel=0; di.giro=0; di.dono=fl.foco; di.foco=fl.foco==FL_CATEGORIAS?rt.alvo:fl.foco==FL_SORTEAR?bcGosto.tipo:0;
  di.pos=(float)di.foco; di.vpos=0; memset(di.fa,0,sizeof di.fa);
  if(fl.foco==FL_CATEGORIAS && !flSemMov()) di.pos-=2.2f;      // chega girando
}
static void diTipo(int d) {
  int tema=diTema();
  rt.tipo=(rt.tipo+d+3)%3;
  if(!bcTemaVale(tema,rt.tipo)) tema=-1;
  rtLista(tema); di.foco=rt.alvo; di.pos=(float)di.foco; di.vpos=0; di.lado=d;
}
static void diOk(void) {
  int k=di.foco;
  if(!di.sub) { if(diSubN(fl.foco)) diAbrir(); else flFazer(fl.foco); return; }
  if(fl.foco==FL_VER) { flFazer(k?FL_FICHA:FL_VER); return; }
  if(fl.foco==FL_SORTEAR) { soComecar(flTema(),k); return; }
  if(di.nivel) { soComecar(diTema(),rt.tipo); return; }
  { int tema=diTema(); flFechar(); if(!bc.ativo) bc_mosaico(1); bcFiltrar(tema,rt.tipo); }
}
// As setas seguem o desenho: no alto, direita anda no sentido do relógio; na
// lateral, baixo; no pé, esquerda. A mesma tecla de novo segue no mesmo sentido,
// então segurar uma seta dá a volta inteira. Para fora abre as opções, para
// dentro fecha.
static void diAndar(int dx,int dy) {
  int n=diN(), i=diIndice(fl.foco);
  float th=diNatural(i), t=dx*cosf(th)+dy*sinf(th), fora=dx*sinf(th)-dy*cosf(th);
  int d=t>=.35f?1:t<=-.35f?-1:0, tecla=dx*2+dy;
  fl.avisoT=0;
  // Na roleta os lados giram; para baixo entra na bolha, onde trocam filmes e séries.
  if(diRoleta()) {
    if(dy) di.nivel=dy>0; else if(di.nivel) diTipo(dx); else { di.foco+=dx; di.lado=dx; }
    return;
  }
  if(di.sub) {
    if(d) { int k=di.foco+d; if(k>=0 && k<diSubN(fl.foco)) { di.foco=k; di.lado=d; } }
    else if(fora<0) di.sub=0;
    return;
  }
  if(di.giro && tecla==di.tecla) d=di.giro;
  di.tecla=tecla; di.giro=d;
  di.lado=d?d:1; di.brilho=1;
  if(d) fl.foco=DI_ORDEM[(i+d+n)%n];
  else if(fora>0) diAbrir();
  else fl.foco=DI_ORDEM[(i+n/2)%n];
}
static float diVolta(float a) { while(a>3.1415927f) a-=6.2831853f; while(a<-3.1415927f) a+=6.2831853f; return a; }
static void diCentro(char *g,size_t ng,char *p,size_t np);
static void diAtualizar(float dt) {
  char g[sizeof di.g],p[sizeof di.p];
  di.a=flPasso(&di.va,di.a,di.sub?1:0,dt,di.sub?(di.dono==FL_CATEGORIAS?12:16):24);
  if(!di.sub && di.a<.01f) { di.a=di.va=0; di.dono=-1; }
  di.pos=flPasso(&di.vpos,di.pos,(float)di.foco,dt,di.dono==FL_CATEGORIAS?13:18);
  for(int i=0;i<4;i++) di.fa[i]=flSemMov()?i==di.foco:anim_mola(di.fa[i],i==di.foco,dt,i==di.foco?NV_MOLA_FOCO:NV_MOLA_DESFOCO);
  di.hub=flSemMov()?di.nivel:anim_mola(di.hub,(float)di.nivel,dt,16);
  // A luz que corre pelos riscos vai pelo lado mais curto até o gomo em foco.
  di.luz=flPasso(&di.vLuz,di.luz,di.luz+diVolta(diNatural(diIndice(fl.foco))-di.luz),dt,13);
  di.brilho=fmaxf(0,di.brilho-dt*1.6f);
  // Quando o que a bolha diz muda, o texto velho sai girando e o novo entra.
  diCentro(g,sizeof g,p,sizeof p);
  if(strcmp(g,di.g)) { snprintf(di.ag,sizeof di.ag,"%s",di.g); snprintf(di.ap,sizeof di.ap,"%s",di.p); snprintf(di.g,sizeof di.g,"%s",g); di.texto=0; }
  snprintf(di.p,sizeof di.p,"%s",p);
  di.texto=flSemMov()?1:fminf(1,di.texto+dt*4.2f);
}

// --- desenho -----------------------------------------------------------------
// Texto em arco, letra por letra. No meio de baixo ele vira para não ficar de
// ponta-cabeça. Devolve a largura, também quando `a` é zero.
static float diVira=-.25f;   // cosseno em que o texto do arco vira para não ficar de cabeça para baixo
static float diArco(int fonte,const char *s,float cx,float cy,float r,float ang,const float c[3],float a) {
  float larg=0,x; int vira=cosf(ang)<diVira; char l[5];
  for(int passo=0;passo<2;passo++) {
    if(passo && a<=.004f) break;
    x=-larg*.5f;
    for(const char *p=s;*p;) {
      int n=1; float w,th; TxtLinha t;
      while(n<4 && (p[n]&0xc0)==0x80) n++;
      memcpy(l,p,n); l[n]=0; p+=n;
      w=txt_largura(fonte,l);
      if(!passo) { larg+=w; continue; }
      th=ang+(vira?-1:1)*(x+w*.5f)/r; x+=w;
      if(*l==' ') continue;
      t=txt_linha_corta(fonte,l,255,255,255,255,400);
      { float px=cx+sinf(th)*r, py=cy-cosf(th)*r;
        gfx_girar(vira?th+3.1415927f:th,px,py);
        txt_desenhar_tom(t,px-t.w*.5f,py-t.h*.5f,c[0],c[1],c[2],a); }
    }
  }
  gfx_sem_girar();
  return larg;
}
static void diIcone(int acao,float x,float y,float s,const float c[3],float a) {
  if(acao==FL_MAIS) { for(int i=-1;i<=1;i++) gfx_cor(bcCirculo(x+i*s*.32f,y,s*.19f),.5f,c[0],c[1],c[2],a); return; }
  flTinta[0]=c[0]; flTinta[1]=c[1]; flTinta[2]=c[2];
  flIcone(acao,x,y,s,a);
  flTinta[0]=flTinta[1]=flTinta[2]=1;
}
static void diCentro(char *g,size_t ng,char *p,size_t np) {
  int t=flTema();
  *p=0;
  if(diRoleta()) {
    int m=diTema();
    if(di.nivel) { snprintf(g,ng,"Sortear"); snprintf(p,np,"%s%s",m<0?"de todo o catálogo":"em ",m<0?"":BC_TEMA[m].nome); }
    else snprintf(g,ng,"%s",m<0?"Tudo":BC_TEMA[m].nome);
    return;
  }
  if(di.sub) {
    snprintf(g,ng,"%s",diSubNome(fl.foco,di.foco));
    if(fl.foco==FL_VER) snprintf(p,np,"%s",di.foco?"sinopse, elenco e notas":"toca agora");
    else snprintf(p,np,"%s%s",t<0?"de todo o catálogo":"em ",t<0?"":BC_TEMA[t].nome);
    return;
  }
  switch(fl.foco) {
    case FL_VER: snprintf(g,ng,"%s",flRotulo(FL_VER)); snprintf(p,np,"%s",fl.meta); break;
    case FL_LISTA: snprintf(g,ng,"%s",fl.salvo?"Na lista":"Minha lista"); snprintf(p,np,"%s",fl.salvo?"OK para tirar":"OK para salvar"); break;
    case FL_NOTA: if(fl.nota) { snprintf(g,ng,"%d,%d",fl.nota/2,fl.nota%2*5); snprintf(p,np,"sua nota"); } else { snprintf(g,ng,"Dar nota"); snprintf(p,np,"de 0 a 5"); } break;
    case FL_VISTO: snprintf(g,ng,"%s",fl.visto?"Já visto":"Já vi"); snprintf(p,np,"%s",fl.visto?"OK para desmarcar":"OK para marcar"); break;
    case FL_SORTEAR: snprintf(g,ng,"Sortear"); snprintf(p,np,"%s%s",t<0?"um título":"em ",t<0?"":BC_TEMA[t].nome); break;
    case FL_CATEGORIAS: snprintf(g,ng,"%d",rt.n-1); snprintf(p,np,"categorias"); break;
    default: snprintf(g,ng,"Mais"); snprintf(p,np,"todas as opções");
  }
}
static void diToque(int k,int b) {
  (void)b;
  if(!fl.aberto || fl.espera>=0) return;
  if(k<0) { if(di.sub) di.sub=di.nivel=0; else flFechar(); }
  else if(k>=140) { di.nivel=0; if(k==150) diOk(); else { di.foco+=k-150; di.lado=k<150?-1:1; } }
  else if(k>=100) { di.foco=k-100; diOk(); }
  else if(fl.foco==k && di.sub) di.sub=0;
  else { di.sub=0; fl.foco=k; diOk(); }
}
// O texto da bolha gira em torno de um ponto abaixo dela, como num mostrador.
static void diBolhaTexto(const char *g,const char *p,float tx,float ty,float u,float th,float a) {
  float K=330*u, lim=(2*138-34)*u; TxtLinha l,q; float w=0,h;
  if(a<.01f || !*g) return;
  l=txt_linha_corta(TXT_TITULO3,g,255,255,255,255,lim); h=l.h;
  if(*p) { q=txt_linha_corta(TXT_BODY,p,255,255,255,255,lim-22*u); w=q.h; }
  for(int i=0;i<(*p?2:1);i++) {
    TxtLinha c=i?q:l; float dy=i?h*.5f+w*.14f:*p?-w*.42f:0, r=K-dy, px=tx+sinf(th)*r, py=ty+K-cosf(th)*r;
    gfx_girar(th,px,py);
    txt_desenhar_tom(c,px-c.w*.5f,py-c.h*.5f,i?.84f:1,i?.89f:1,i?.97f:1,a);
  }
  gfx_sem_girar();
}
// A ROLETA em volta do disco: onze casas, a do alto mais larga e acesa. A lista
// é infinita; o que não cabe troca lá embaixo, onde a casa entra e sai cortada.
#define DI_CASAS 11
static float diCasa(float x) { return (6.2831853f-.20f)/DI_CASAS*x+.10f*anim_clamp(x,-1,1); }
static void diRodaDesenhar(float tx,float ty,float u,float ab,float t,float claro,float escuro,int arco) {
  static const float CLARO[3]={.930f,.945f,.985f}, ESCURO[3]={.030f,.032f,.045f};
  float r0=(258+38)*u-44*u*(1-ab), r1=r0+100*u, lim=DI_CASAS*.5f, vel=anim_clamp(fabsf(di.vpos)*.16f,0,1);
  int base=(int)floorf(di.pos+.5f);
  // Os riscos de fora giram com a roda e acendem ao passar pelo alto.
  for(int j=0;j<DI_CASAS*4 && !bcSimples();j++) {
    int m=(int)ceilf((di.pos-lim)*4)+j; float x=(m+.5f)*.25f-di.pos, th=diCasa(x), lz, a, h, rr=r1+(20+14*anim_clamp(1-fabsf(x),0,1))*u;
    int g=(m%4+4)%4==1;
    lz=expf(-th*th/.05f)*(.30f+.70f*vel); a=anim_clamp(ab*2.2f-1-fabsf(th)*.25f,0,1)*t*anim_mistura(g?.58f:.28f,1,lz); h=((g?14:8)+9*lz)*u;
    if(a<.02f) continue;
    gfx_girar(th,tx+sinf(th)*(rr+h*.5f),ty-cosf(th)*(rr+h*.5f));
    gfx_cor((GfxRect){tx+sinf(th)*(rr+h*.5f)-1.2f*u,ty-cosf(th)*(rr+h*.5f)-h*.5f,2.4f*u,h},.08f,anim_mistura(.80f,.36f,lz),anim_mistura(.88f,.78f,lz),1,a);
  }
  gfx_sem_girar();
  diVira=-.45f;
  for(int passo=0;passo<2;passo++) for(int k=-DI_CASAS/2-1;k<=DI_CASAS/2+1;k++) {
    float x=base+k-di.pos, x0=fmaxf(x-.5f,-lim), x1=fminf(x+.5f,lim), f=anim_clamp(1-fabsf(x),0,1), a0,a1,th,k2,cor[4],tin[3],rm,lt;
    const char *nome=diSubNome(FL_CATEGORIAS,base+k);
    if((k==0)!=passo || x1-x0<.06f) continue;
    f=f*f*(3-2*f); a0=diCasa(x0); a1=diCasa(x1); th=(a0+a1)*.5f; rm=(r0+r1)*.5f;
    k2=anim_clamp(ab*2.1f-fabsf(th)*.36f,0,1)*t;      // abre do alto para os dois lados
    if(k2<=.01f) continue;
    for(int c=0;c<3;c++) { cor[c]=anim_mistura(CLARO[c],ESCURO[c],f); tin[c]=anim_mistura(c==2?.10f:.072f,1,f); }
    cor[3]=anim_mistura(claro,escuro,f);
    bc_gomo(tx,ty,r0,r1+12*u*f,th,(a1-a0)*.5f-3.5f*u/rm,fminf(18*u,(a1-a0)*rm*.4f),cor,(arco?1:-1)*f*ab*(1-di.hub),k2);
    // Some por um instante quando vira de lado ou é cortado, para não piscar.
    lt=anim_clamp((x1-x0)*2.4f-1.4f,0,1)*anim_clamp(fabsf(cosf(th)-diVira)*9-.2f,0,1);
    { float cabe=f>.02f && diArco(TXT_HEADLINE,nome,tx,ty,rm,0,tin,0)<(a1-a0)*rm-34*u?anim_clamp(f*2-.6f,0,1):0;
      diArco(TXT_BODY,nome,tx,ty,rm+6*u*f,th,tin,k2*lt*(1-cabe));
      diArco(TXT_HEADLINE,nome,tx,ty,rm+6*u*f,th,tin,k2*lt*cabe); }
    if(fl.aberto) { float px=tx+sinf(th)*rm, py=ty-cosf(th)*rm; ponteiro_alvo(px-70*u,py-46*u,140*u,92*u,NULL,diToque,150+k,0); }
  }
  diVira=-.25f;
}
static void diDesenhar(void) {
  static const float CLARO[3]={.930f,.945f,.985f}, ESCURO[3]={.030f,.032f,.045f}, BRANCO[3]={1,1,1}, TINTA[3]={.07f,.075f,.10f};
  float op=anim_clamp(.72f+.28f*ajustes_vidro_opacidade()/.78f,.8f,1.1f), rola=di.dono==FL_CATEGORIAS?anim_clamp(di.a,0,1):0, vira0=-diVolta(diNatural(diIndice(FL_CATEGORIAS)))*rola;
  float u=bcEscala(), t=anim_clamp(fl.anim,0,1), cx,cy,tx,ty,s, soma=0,desl=0,fs=0, w[FL_N],ini[FL_N], R0=150*u,R1=258*u,H=138*u, sub=anim_clamp(di.a,0,1);
  int n=diN(), arco=ajustes_vidro() && ajustes_vidro_iris()!=2 && !gfx_efeitos_minimos();
  int vidro=ajustes_vidro() && !gfx_efeitos_minimos();
  float claro=vidro?.72f*op:.95f, escuro=vidro?.62f*op:.95f;
  if(t<=.004f) return;
  gfx_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,.016f,.022f,.042f,.62f*t);
  cx=fl.origem.x+fl.origem.w*.5f; cy=fl.origem.y+fl.origem.h*.5f;
  tx=anim_clamp(cx,450*u,NV_TELA_W-450*u); ty=anim_clamp(cy,410*u,NV_TELA_H-(fl.daHome?500:496)*u);
  // A roleta ocupa a altura da tela: o disco desliza até ela caber.
  tx=anim_mistura(tx,anim_clamp(tx,470*u,NV_TELA_W-470*u),rola); ty=anim_mistura(ty,NV_TELA_H*.5f,rola);
  { float q=(di.dono==FL_CATEGORIAS?460:375)*u; bc_fundo_ler((GfxRect){tx-q,ty-q,2*q,2*q}); }
  s=flSemMov()?1:.70f+.30f*t;
  if(fl.aberto) ponteiro_alvo(0,0,NV_TELA_W,NV_TELA_H,NULL,diToque,-1,0);
  gfx_transformar(tx,ty,s,(cx-tx)*(1-t)*(1-t),(cy-ty)*(1-t)*(1-t));
  // Quem tem o foco ganha espaço e os outros se apertam, cada um na sua mola.
  for(int i=0;i<n;i++) {
    float f=anim_clamp(fl.fa[DI_ORDEM[i]],0,1), v=anim_clamp(fl.fa[DI_ORDEM[(i+1)%n]],0,1)+anim_clamp(fl.fa[DI_ORDEM[(i+n-1)%n]],0,1);
    w[i]=.72f+1.25f*f+.34f*v; soma+=w[i];
  }
  { float ac=0; for(int i=0;i<n;i++) { float f=anim_clamp(fl.fa[DI_ORDEM[i]],0,1); w[i]*=6.2831853f/soma; ini[i]=ac; ac+=w[i]; desl+=f*(diNatural(i)-ini[i]-w[i]*.5f); fs+=f; } }
  if(fs>.001f) desl/=fs;
  desl+=vira0;
  // Os riscos em volta acompanham a abertura de cada gomo.
  for(int i=0;i<n && !bcSimples();i++) for(int k=0;k<6;k++) {
    int ac=DI_ORDEM[i]; float f=anim_clamp(fl.fa[ac],0,1), th=ini[i]+desl+w[i]*(k+.5f)/6, perto=diVolta(th-di.luz-vira0)/.17f, lz=(.25f+.75f*di.brilho)*expf(-perto*perto),
      a=anim_clamp(t*2.4f-1-i*.09f,0,1)*(1-(di.dono==FL_CATEGORIAS?1:f)*sub), rr=R1+(30*f+13)*u, h=((k%3==1?15:9)+9*lz)*u;
    a*=anim_mistura(k%3==1?.62f:.30f,1,lz);
    if(a<.02f) continue;
    gfx_girar(th,tx+sinf(th)*(rr+h*.5f),ty-cosf(th)*(rr+h*.5f));
    gfx_cor((GfxRect){tx+sinf(th)*(rr+h*.5f)-1.2f*u,ty-cosf(th)*(rr+h*.5f)-h*.5f,2.4f*u,h},.08f,anim_mistura(.80f,.36f,lz),anim_mistura(.88f,.78f,lz),1,a);
  }
  gfx_sem_girar();
  // Dois passos: quem tem o foco por cima, com o brilho sobre os vizinhos.
  for(int passo=0;passo<2;passo++) for(int i=0;i<n;i++) {
    int ac=DI_ORDEM[i], foco=ac==fl.foco; float f=anim_clamp(fl.fa[ac],0,1), k=flSemMov()?t:anim_saida(anim_clamp(t*1.75f-i*.11f,0,1));
    float recua=1-.28f*rola*(1-f), th=ini[i]+desl+w[i]*.5f, r0=R0*(.55f+.45f*k), r1=r0+(R1-R0+26*u*f-(foco&&fl.ok?8*u:0)+(foco?10*u*fl.dip:0))*k, cor[4], tin[3], rm=(r0+r1)*.5f;
    int liga=(ac==FL_LISTA && fl.salvo)||(ac==FL_VISTO && fl.visto)||(ac==FL_NOTA && fl.nota);
    if(foco!=passo || k<=.01f) continue;
    for(int c=0;c<3;c++) { cor[c]=anim_mistura(liga?(c==0?.70f:c==1?.80f:1.0f):CLARO[c],ESCURO[c],f); tin[c]=anim_mistura(TINTA[c],BRANCO[c],f); }
    cor[3]=anim_mistura(claro,escuro,f);
    bc_gomo(tx,ty,r0,r1,th,w[i]*.5f-3.5f*u/rm,17*u,cor,(arco?1:-1)*f*(1-sub),k*t*recua);
    { const char *nome=ac==FL_VER?flRotulo(FL_VER):ac==FL_LISTA?"Lista":ac==FL_NOTA?"Nota":ac==FL_VISTO?"Já vi":ac==FL_SORTEAR?"Sortear":ac==FL_CATEGORIAS?"Categorias":"Mais";
      float is=(36+4*f)*u, larg=diArco(TXT_HEADLINE,nome,tx,ty,rm,th,tin,0), meio=(is+14*u+larg)*.5f, mostra=anim_clamp(f*2.2f-1.2f,0,1)*k*t;
      int cabe=meio*2<w[i]*rm-40*u, vira=cosf(th)<-.25f;
      float di_=cabe?anim_saida(f)*(meio-is*.5f)/rm*(vira?1:-1):0, ti=th+di_, ix=tx+sinf(ti)*rm, iy=ty-cosf(ti)*rm;
      if(fl.espera>=0 && foco) gfx_arco(bcCirculo(ix,iy,is),5*u,fmodf(fl.tempo*.9f,1),.28f,.63f,.89f,1,t);
      else diIcone(ac,ix,iy,is,tin,k*t);
      if(cabe && mostra>.01f) diArco(TXT_HEADLINE,nome,tx,ty,rm,th+(vira?-1:1)*(meio-larg*.5f)/rm,tin,mostra); }
    if(fl.aberto) { float px=tx+sinf(th)*rm, py=ty-cosf(th)*rm; ponteiro_alvo(px-52*u,py-52*u,104*u,104*u,NULL,diToque,ac,0); }
  }
  // O segundo anel, em volta do gomo que abriu.
  if(sub>.01f && di.dono>=0 && di.dono!=FL_CATEGORIAS) {
    int m=diSubN(di.dono);
    float base=diNatural(diIndice(di.dono)), r0=R1+38*u-40*u*(1-sub), r1=r0+66*u, rm=(r0+r1)*.5f, larg[4], ac=0, mids[4];
    for(int i=0;i<m;i++) { larg[i]=(diArco(TXT_BODY,diSubNome(di.dono,i),tx,ty,rm,0,TINTA,0)+54*u)/rm; mids[i]=ac+larg[i]*.5f; ac+=larg[i]; }
    for(int passo=0;passo<2;passo++) for(int i=0;i<m;i++) {
      float rel=mids[i]-ac*.5f, th=base+rel, f=anim_clamp(di.fa[i],0,1), k=anim_clamp(sub*1.7f-fabsf(rel)*.55f,0,1), cor[4], tin[3];
      if((i==di.foco)!=passo || k<=.01f) continue;
      for(int c=0;c<3;c++) { cor[c]=anim_mistura(CLARO[c],ESCURO[c],f); tin[c]=anim_mistura(TINTA[c],BRANCO[c],f); }
      cor[3]=anim_mistura(claro,escuro,f);
      bc_gomo(tx,ty,r0,r1+6*u*f,th,larg[i]*.5f-3.5f*u/rm,16*u,cor,(arco?1:-1)*f*sub,k*t);
      diArco(TXT_BODY,diSubNome(di.dono,i),tx,ty,rm+2*u*f,th,tin,k*t);
      if(fl.aberto) { float px=tx+sinf(th)*rm, py=ty-cosf(th)*rm; ponteiro_alvo(px-60*u,py-34*u,120*u,68*u,NULL,diToque,100+i,0); }
    }
  }
  if(rola>.01f && rt.n) diRodaDesenhar(tx,ty,u,rola,t,claro,escuro,arco);
  // A bolha: começa cápsula, termina disco, e diz o que o OK faz.
  { float m=flSemMov()?1:anim_suave(anim_clamp(t*1.25f,0,1)), lw=anim_mistura(300*u,2*H,m), lh=anim_mistura(78*u,2*H,m), a=anim_clamp(t*2.4f-1.4f,0,1), k=anim_saida(di.texto);
    float cor[4]={.040f,.048f,.085f,(vidro?.40f:.92f)*op}, desce=26*u*rola, hub=di.hub*rola;
    GfxRect r={tx-lw*.5f,ty-lh*.5f,lw,lh};
    bc_bolha(r,cor,t);
    if(hub>.02f && !bc_iris_foco(r,.5f,6*u,hub*t)) gfx_anel(r,.5f,4*u,.93f,.97f,1,.95f*hub*t);
    if(fl.aberto) ponteiro_alvo(r.x,r.y,r.w,r.h,NULL,diToque,-1,0);
    if(k<1) diBolhaTexto(di.ag,di.ap,tx,ty-desce,u,-di.lado*.62f*k,a*anim_clamp(1-k*1.7f,0,1));
    diBolhaTexto(di.g,di.p,tx,ty-desce,u,di.lado*.62f*(1-k),a*anim_clamp(k*1.7f-.7f,0,1));
    // Na roleta, filmes ou séries mora na bolha; as setas acendem quando os lados a trocam.
    if(rola>.02f) {
      const char *tp=BC_TIPO[rt.tipo]; float cy2=ty+58*u, lg=txt_largura(TXT_BODY,tp)+76*u, b=rola*rola*t; GfxRect q={tx-lg*.5f,cy2-23*u,lg,46*u};
      gfx_cor(q,.5f,1,1,1,(.10f+.14f*di.hub)*b); gfx_anel(q,.5f,1.5f*u,.90f,.95f,1,(.24f+.42f*di.hub)*b);
      flSeta(q.x+20*u,cy2,12*u,-1,(.45f+.55f*di.hub)*b); flSeta(q.x+q.w-20*u,cy2,12*u,1,(.45f+.55f*di.hub)*b);
      bcTexto(TXT_BODY,tp,tx,cy2,lg-60*u,0,b);
    } }
  // O título, embaixo.
  { char l[288]; float a=anim_clamp(t*2-1,0,1)*(1-rola), lw; GfxRect r; int av=fl.avisoT>0 && fl.aviso;
    snprintf(l,sizeof l,"%s%s%s",fl.titulo,fl.meta[0]?"  ·  ":"",fl.meta);
    if(av) snprintf(l,sizeof l,"%s",fl.aviso); else if(fl.espera>=0) snprintf(l,sizeof l,"Um instante");
    lw=fminf(txt_largura(TXT_BODY,l)+72*u,860*u); r=(GfxRect){tx-lw*.5f,ty+404*u,lw,58*u};
    bcPainel(r,.5f,a); bcTexto(TXT_BODY,l,tx,r.y+r.h*.5f,lw-44*u,0,a); }
  gfx_sem_transformar();
}
