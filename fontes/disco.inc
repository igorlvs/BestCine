// O MENU EM DISCO: a segunda forma do menu de segurar OK (Ajustes > Ao segurar
// OK). Uma cápsula nasce no título e vira um disco; o gomo em foco cresce e
// escurece, empurrando os outros, e o OK abre as opções dele num segundo anel.
// As ações, a ficha pedida e a espera são as do menu flutuante (fl).
void bc_gomo(float cx,float cy,float r0,float r1,float ang,float meia,float canto,const float cor[4],float iris,float a);
static const int DI_ORDEM[FL_N]={FL_VER,FL_LISTA,FL_NOTA,FL_VISTO,FL_SORTEAR,FL_CATEGORIAS,FL_MAIS};

static int diN(void) { return fl.daHome?FL_N:FL_N-1; }
static int diIndice(int acao) { for(int i=0;i<FL_N;i++) if(DI_ORDEM[i]==acao) return i; return 0; }
static float diNatural(int i) { return i*6.2831853f/diN(); }
static int diSubN(int acao) { return acao==FL_VER?2:acao==FL_SORTEAR?3:acao==FL_CATEGORIAS?rt.n:0; }
static const char *diSubNome(int acao,int k) {
  if(acao==FL_VER) return k?"Abrir ficha":flRotulo(FL_VER);
  if(acao==FL_SORTEAR) return BC_TIPO[k];
  k=rt.lista[k]; return k?BC_TEMA[k-1].nome:"Tudo";
}
static void diZerar(void) { memset(&di,0,sizeof di); di.visto=-1; bcLerGosto(); rt.tipo=bcGosto.tipo; rtLista(flTema()); }
static void diAbrir(void) {
  if(!diSubN(fl.foco)) return;
  if(fl.foco==FL_CATEGORIAS) { rt.tipo=bcGosto.tipo; rtLista(flTema()); }
  di.sub=1; di.giro=0; di.foco=fl.foco==FL_CATEGORIAS?rt.alvo:fl.foco==FL_SORTEAR?bcGosto.tipo:0;
  di.pos=(float)di.foco; di.vpos=0; memset(di.fa,0,sizeof di.fa);
}
static void diOk(void) {
  int k=di.foco;
  if(!di.sub) { if(diSubN(fl.foco)) diAbrir(); else flFazer(fl.foco); return; }
  if(fl.foco==FL_VER) { flFazer(k?FL_FICHA:FL_VER); return; }
  if(fl.foco==FL_SORTEAR) { soComecar(flTema(),k); return; }
  { int tema=rt.lista[k]-1; flFechar(); if(!bc.ativo) bc_mosaico(1); bcFiltrar(tema,bcGosto.tipo); }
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
  if(di.sub) {
    if(d) { int k=di.foco+d; if(k>=0 && k<diSubN(fl.foco)) di.foco=k; }
    else if(fora<0) di.sub=0;
    return;
  }
  if(di.giro && tecla==di.tecla) d=di.giro;
  di.tecla=tecla; di.giro=d;
  if(d) fl.foco=DI_ORDEM[(i+d+n)%n];
  else if(fora>0) diAbrir();
  else fl.foco=DI_ORDEM[(i+n/2)%n];
}
static void diAtualizar(float dt) {
  int quem=fl.foco*1000+(di.sub?di.foco+1:0);
  di.a=flPasso(&di.va,di.a,di.sub?1:0,dt,di.sub?16:24);
  if(!di.sub && di.a<.01f) di.a=di.va=0;
  di.pos=flPasso(&di.vpos,di.pos,(float)di.foco,dt,18);
  for(int i=0;i<=BC_NTEMA;i++) di.fa[i]=flSemMov()?i==di.foco:anim_mola(di.fa[i],i==di.foco,dt,i==di.foco?NV_MOLA_FOCO:NV_MOLA_DESFOCO);
  if(quem!=di.visto) { di.visto=quem; di.texto=0; }
  di.texto=flSemMov()?1:fminf(1,di.texto+dt*7);
}

// --- desenho -----------------------------------------------------------------
// Texto em arco, letra por letra. No meio de baixo ele vira para não ficar de
// ponta-cabeça. Devolve a largura, também quando `a` é zero.
static float diArco(int fonte,const char *s,float cx,float cy,float r,float ang,const float c[3],float a) {
  float larg=0,x; int vira=cosf(ang)<-.25f; char l[5];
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
  if(di.sub) {
    snprintf(g,ng,"%s",diSubNome(fl.foco,di.foco));
    if(fl.foco==FL_VER) snprintf(p,np,"%s",di.foco?"sinopse, elenco e notas":"toca agora");
    else if(fl.foco==FL_SORTEAR) snprintf(p,np,"%s%s",t<0?"de todo o catálogo":"em ",t<0?"":BC_TEMA[t].nome);
    else snprintf(p,np,"%s",BC_TIPO[bcGosto.tipo]);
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
  if(k<0) { if(di.sub) di.sub=0; else flFechar(); }
  else if(k>=100) { di.foco=k-100; diOk(); }
  else if(fl.foco==k && di.sub) di.sub=0;
  else { di.sub=0; fl.foco=k; diOk(); }
}
static void diDesenhar(void) {
  static const float CLARO[3]={.885f,.905f,.955f}, ESCURO[3]={.030f,.032f,.045f}, BRANCO[3]={1,1,1}, TINTA[3]={.07f,.075f,.10f};
  float u=bcEscala(), t=anim_clamp(fl.anim,0,1), cx,cy,tx,ty,s, soma=0,desl=0,fs=0, w[FL_N],ini[FL_N], R0=150*u,R1=258*u,H=138*u, sub=anim_clamp(di.a,0,1);
  int n=diN(), arco=ajustes_vidro() && ajustes_vidro_iris()!=2 && !gfx_efeitos_minimos();
  char g[96],p[128];
  if(t<=.004f) return;
  gfx_cor((GfxRect){0,0,NV_TELA_W,NV_TELA_H},0,.016f,.022f,.042f,.62f*t);
  cx=fl.origem.x+fl.origem.w*.5f; cy=fl.origem.y+fl.origem.h*.5f;
  tx=anim_clamp(cx,450*u,NV_TELA_W-450*u); ty=anim_clamp(cy,410*u,NV_TELA_H-(fl.daHome?500:496)*u);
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
  // Os riscos em volta acompanham a abertura de cada gomo.
  for(int i=0;i<n && !bcSimples();i++) for(int k=0;k<6;k++) {
    int ac=DI_ORDEM[i]; float f=anim_clamp(fl.fa[ac],0,1), th=ini[i]+desl+w[i]*(k+.5f)/6, a=anim_clamp(t*2-1,0,1)*(k%3==1?.62f:.30f)*(1-sub*f), rr=R1+(30*f+13)*u, h=(k%3==1?15:9)*u;
    if(a<.02f) continue;
    gfx_girar(th,tx+sinf(th)*(rr+h*.5f),ty-cosf(th)*(rr+h*.5f));
    gfx_cor((GfxRect){tx+sinf(th)*(rr+h*.5f)-1.2f*u,ty-cosf(th)*(rr+h*.5f)-h*.5f,2.4f*u,h},.08f,.80f,.88f,1,a);
  }
  gfx_sem_girar();
  // Dois passos: quem tem o foco por cima, com o brilho sobre os vizinhos.
  for(int passo=0;passo<2;passo++) for(int i=0;i<n;i++) {
    int ac=DI_ORDEM[i], foco=ac==fl.foco; float f=anim_clamp(fl.fa[ac],0,1), k=flSemMov()?t:anim_saida(anim_clamp(t*1.75f-i*.11f,0,1));
    float th=ini[i]+desl+w[i]*.5f, r0=R0*(.55f+.45f*k), r1=r0+(R1-R0+26*u*f-(foco&&fl.ok?8*u:0)+(foco?10*u*fl.dip:0))*k, cor[4], tin[3], rm=(r0+r1)*.5f;
    int liga=(ac==FL_LISTA && fl.salvo)||(ac==FL_VISTO && fl.visto)||(ac==FL_NOTA && fl.nota);
    if(foco!=passo || k<=.01f) continue;
    for(int c=0;c<3;c++) { cor[c]=anim_mistura(liga?(c==0?.70f:c==1?.80f:1.0f):CLARO[c],ESCURO[c],f); tin[c]=anim_mistura(TINTA[c],BRANCO[c],f); }
    cor[3]=.95f;
    bc_gomo(tx,ty,r0,r1,th,w[i]*.5f-3.5f*u/rm,17*u,cor,(arco?1:-1)*f*(1-sub),k*t);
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
  if(sub>.01f && diSubN(fl.foco)) {
    int m=diSubN(fl.foco), rola=fl.foco==FL_CATEGORIAS;
    float base=diNatural(diIndice(fl.foco)), r0=R1+38*u-40*u*(1-sub), r1=r0+66*u, rm=(r0+r1)*.5f, larg[BC_NTEMA+1], ac=0, alvo=0, mids[BC_NTEMA+1];
    for(int i=0;i<m;i++) { larg[i]=(diArco(TXT_BODY,diSubNome(fl.foco,i),tx,ty,rm,0,TINTA,0)+54*u)/rm; mids[i]=ac+larg[i]*.5f; ac+=larg[i]; }
    if(rola) { int q=(int)anim_clamp(floorf(di.pos),0,m-1); float fr=anim_clamp(di.pos-q,0,1); alvo=mids[q]+(q+1<m?(mids[q+1]-mids[q])*fr:0); } else alvo=ac*.5f;
    for(int passo=0;passo<2;passo++) for(int i=0;i<m;i++) {
      float rel=mids[i]-alvo, th=base+rel, f=anim_clamp(di.fa[i],0,1), k=anim_clamp(sub*1.7f-fabsf(rel)*.55f,0,1), cor[4], tin[3];
      if((i==di.foco)!=passo) continue;
      if(rola) k*=1-anim_clamp((fabsf(rel)-.95f)/.35f,0,1);
      if(k<=.01f) continue;
      for(int c=0;c<3;c++) { cor[c]=anim_mistura(CLARO[c],ESCURO[c],f); tin[c]=anim_mistura(TINTA[c],BRANCO[c],f); }
      cor[3]=.95f;
      bc_gomo(tx,ty,r0,r1+6*u*f,th,larg[i]*.5f-3.5f*u/rm,16*u,cor,(arco?1:-1)*f*sub,k*t);
      diArco(TXT_BODY,diSubNome(fl.foco,i),tx,ty,rm+2*u*f,th,tin,k*t);
      if(fl.aberto) { float px=tx+sinf(th)*rm, py=ty-cosf(th)*rm; ponteiro_alvo(px-60*u,py-34*u,120*u,68*u,NULL,diToque,100+i,0); }
    }
  }
  // O miolo: começa cápsula, termina disco, e diz o que o OK faz.
  { float m=flSemMov()?1:anim_suave(anim_clamp(t*1.25f,0,1)), lw=anim_mistura(300*u,2*H,m), lh=anim_mistura(78*u,2*H,m), a=di.texto*anim_clamp(t*2.4f-1.4f,0,1);
    GfxRect r={tx-lw*.5f,ty-lh*.5f,lw,lh};
    gfx_cor(r,.5f,anim_mistura(.05f,.945f,m),anim_mistura(.055f,.955f,m),anim_mistura(.08f,.985f,m),t);
    if(fl.aberto) ponteiro_alvo(r.x,r.y,r.w,r.h,NULL,diToque,-1,0);
    diCentro(g,sizeof g,p,sizeof p);
    { TxtLinha l=txt_linha_corta(TXT_TITULO3,g,255,255,255,255,2*H-34*u), q=txt_linha_corta(TXT_BODY,p,255,255,255,255,2*H-52*u);
      float dy=(1-di.texto)*8*u;
      txt_desenhar_tom(l,tx-l.w*.5f,ty-(p[0]?l.h*.82f:l.h*.5f)+dy,TINTA[0],TINTA[1],TINTA[2],a);
      if(p[0]) txt_desenhar_tom(q,tx-q.w*.5f,ty+q.h*.30f+dy,.33f,.36f,.45f,a); } }
  // O título, embaixo.
  { char l[288]; float a=anim_clamp(t*2-1,0,1), lw; GfxRect r; int av=fl.avisoT>0 && fl.aviso;
    snprintf(l,sizeof l,"%s%s%s",fl.titulo,fl.meta[0]?"  ·  ":"",fl.meta);
    if(av) snprintf(l,sizeof l,"%s",fl.aviso); else if(fl.espera>=0) snprintf(l,sizeof l,"Um instante");
    lw=fminf(txt_largura(TXT_BODY,l)+72*u,860*u); r=(GfxRect){tx-lw*.5f,ty+404*u,lw,58*u};
    bcPainel(r,.5f,a); bcTexto(TXT_BODY,l,tx,r.y+r.h*.5f,lw-44*u,0,a); }
  gfx_sem_transformar();
}
