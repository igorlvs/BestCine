"""Monta o BestCine Prisma a partir do APK Lite universal e do código GPL da versão em base.json."""
from concurrent.futures import ThreadPoolExecutor
import copy, json, os, re, struct, sys, tempfile, subprocess, hashlib, zipfile, shutil
from pathlib import Path
from elftools.elf.elffile import ELFFile
from datetime import datetime, timedelta, timezone
from cryptography import x509
from cryptography.hazmat.primitives import hashes, serialization as ser
from cryptography.hazmat.primitives.asymmetric import rsa

FONTES=('guia.c','home.c','menu.c','perfil.c','perfilsel.c','botoes.c','gfx.c','ajustes.c','agendaui.c','detail.c','reacao.c','ctxmenu.c','ctxlista.c','atualizacao.c','notasfontes.c','formato.c','spotlight.c')

# O ícone e a faixa da TV são achados pelo conteúdo, porque o nome deles muda a cada APK.
MARCA={'15460a8cee0b5381d04e8d515d465e426ebfbc376450e30827de3fe8eefec7fd':'icone.png','f3f14b352dd47aa9c125dad415dcddb54f251f135778994c53f68f20624f8fed':'faixa.png','0bfc6232fd75db6178b460b4224343a357e87d1391cf3bf26545a7c82bb91da2':'icone-ajustes.png'}

def trocar_nome(arsc,de,para):
    """Troca um texto do resources.arsc por outro de tamanho diferente."""
    tipo,cab,_=struct.unpack_from('<HHI',arsc,0)
    assert (tipo,cab)==(2,12)
    tipo,cab,tam,n,estilos,flags,ini,ini_estilos=struct.unpack_from('<HHIIIIII',arsc,12)
    assert tipo==1 and flags&256, 'A tabela de textos não é UTF-8'
    pool=arsc[12:12+tam]
    posicoes=list(struct.unpack_from(f'<{n}I',pool,cab))
    velho=bytes([len(de.decode()),len(de)])+de+b'\0'
    novo=bytes([len(para.decode()),len(para)])+para+b'\0'
    i=pool.index(velho,ini)
    assert pool.count(velho)==1 and i-ini in posicoes and max(len(de),len(para))<128
    fim=ini_estilos or tam
    ultimo=max(posicoes)+ini
    p=ultimo+(1 if pool[ultimo]<128 else 2)
    q=p+(1 if pool[p]<128 else 2)
    fim_textos=q+(pool[p] if pool[p]<128 else (pool[p]&127)<<8|pool[p+1])+1
    textos=pool[ini:i]+novo+pool[i+len(velho):max(fim_textos,i+len(velho))]
    textos+=b'\0'*(-len(textos)%4)
    dif=len(novo)-len(velho)
    posicoes=[x+dif if x>i-ini else x for x in posicoes]
    cresce=len(textos)-(fim-ini)
    cabeca=bytearray(pool[:ini])
    struct.pack_into(f'<{n}I',cabeca,cab,*posicoes)
    struct.pack_into('<I',cabeca,4,tam+cresce)
    if ini_estilos: struct.pack_into('<I',cabeca,24,ini_estilos+cresce)
    saida=bytearray(arsc[:12]+cabeca+textos+pool[fim:]+arsc[12+tam:])
    struct.pack_into('<I',saida,4,len(saida))
    return bytes(saida)

def run(*args):
    subprocess.run(list(map(str,args)),check=True)

def keys(folder):
    folder.mkdir(parents=True,exist_ok=True)
    key,cert=folder/'guia.pk8',folder/'guia.pem'
    if key.exists() and cert.exists(): return key,cert
    assert not key.exists() and not cert.exists()
    k=rsa.generate_private_key(public_exponent=65537,key_size=3072)
    name=x509.Name([x509.NameAttribute(x509.NameOID.COMMON_NAME,'Guia TV local')])
    now=datetime.now(timezone.utc)
    c=(x509.CertificateBuilder().subject_name(name).issuer_name(name).public_key(k.public_key())
       .serial_number(x509.random_serial_number()).not_valid_before(now-timedelta(days=2))
       .not_valid_after(now+timedelta(days=10000)).sign(k,hashes.SHA256()))
    key.write_bytes(k.private_bytes(ser.Encoding.DER,ser.PrivateFormat.PKCS8,ser.NoEncryption()))
    cert.write_bytes(c.public_bytes(ser.Encoding.PEM))
    return key,cert

here=Path(__file__).resolve().parent
apk,src,includes,dest=map(lambda x:Path(x).resolve(),sys.argv[1:])
base=json.loads((here/'base.json').read_text('utf8'))
assert hashlib.sha256(apk.read_bytes()).hexdigest()==base['apk_sha256'], 'O APK não é o da versão em base.json'
pendentes=[f.name for f in here.iterdir() if f.suffix in ('.c','.h','.inc') and re.search(rb'^(<{7}|>{7}) ',f.read_bytes(),re.M)]
assert not pendentes, ('Conflitos por resolver',pendentes)
assert (src/'guia.h').exists()
# A versão desta edição é a do original mais o número da edição: 1.1.39.1, 1.1.39.2...
# O código do Android precisa subir a cada release, ou a atualização pelo app falha.
versao=f"{base['versao']}.{base['edicao']}"
a,b,c=map(int,base['versao'].split('.'))
codigo=a*10000+b*100+c
assert 1<=base['edicao']<=99
dest.parent.mkdir(exist_ok=True,parents=True)
key,cert=keys(Path(os.environ['LOCALAPPDATA'])/'BestCineGuiaLocal')
signer=Path(shutil.which('zipalign')).parent/'lib'/'apksigner.jar'
# Uma versão nova só entra se vier assinada pelo mesmo autor das anteriores.
certs=subprocess.run(['java','-jar',str(signer),'verify','--print-certs',str(apk)],check=True,capture_output=True,text=True).stdout
assert re.findall(r'certificate SHA-256 digest: (\w+)',certs)==[base['certificado_sha256']], certs
with tempfile.TemporaryDirectory() as temp, zipfile.ZipFile(apk) as z:
    tmp=Path(temp)
    raw=tmp/'raw.apk'
    aligned=tmp/'aligned.apk'
    # A tela de Ajustes vem do código original; aqui só saem as menções à aba
    # Explorar, que virou o Mosaico.
    ajuda=tmp/'ajuda'; ajuda.mkdir()
    trocas={
        'ajustes_ux_guia_dados.inc':[('{ 6, "Explorar", "aj_telescope", 0, "s-explorar"','{ 6, "Mosaico", "aj_telescope", 0, "s-explorar"'),
            ('"Um céu com as suas histórias: o que você viu ligado ao que vem a seguir. Setas navegam, OK abre."','"Um mural sem fim de filmes e séries. No alto, escolha a categoria e o tipo; setas navegam, OK abre."'),
            ('"Menu › Explorar", -1, GT_EXPLORAR','"Menu › Mosaico", -1, GT_NADA'),
            ('Explorar, Guia TV, Agenda e Perfil','Guia TV, Agenda e Perfil'),('Trailer, Explorar e Trocar arte','Trailer e Trocar arte')],
        'ajustes_ux_guia.inc':[('a agenda das séries e o Explorar.','a agenda das séries e o Mosaico.')],
        'ajustes_ux_previa.inc':[('"Início", "Explorar", "Ajustes"','"Início", "Mosaico", "Ajustes"')],
        'ajustes_ux_secoes.inc':[('"Explorar", AJ_MENU_EXPLORAR','"Mosaico", -1'),('"Buscar", "Explorar"','"Buscar", "Mosaico"'),
            ('case AJ_MENU_ORDEM_EDITAR: case AJ_INICIO_CONTEUDO:\n      return AJC_HOME_BARRA','case AJ_MENU_ORDEM_EDITAR: case AJ_INICIO_CONTEUDO: case AJ_MENU_NOMES:\n      return AJC_HOME_BARRA'),
            ('case AJ_MENU_CARTAZ: return AJC_CAR_FOCO','case AJ_MENU_CARTAZ: case AJ_OK_SEGURAR: return AJC_CAR_FOCO'),
            ('case AJ_VIDRO_QUALIDADE: return AJC_APA_VIDRO','case AJ_VIDRO_QUALIDADE: case AJ_VIDRO_TIPO: case AJ_VIDRO_IRIS: return AJC_APA_VIDRO'),
            ('  CVID(352, 230, 252, 94, 22);\n  for (i = 0; i < 5; i++) {','  bcAmostras(CR(352, 36, 252, 178), ajArte(AJA_FUNDO, A));\n  ajcFoco(AJ_VIDRO_TIPO, 352, 36, 252, 178, 22);\n  ajcFoco(AJ_VIDRO_IRIS, 352, 36, 252, 178, 22);\n  CVID(352, 230, 252, 94, 22);\n  for (i = 0; i < 5; i++) {'),
            ('static void ajcApaVidro(int A) {','#include "bc_amostras.inc"\nstatic void ajcApaVidro(int A) {')],
        # Os quatro ajustes desta edição: tipo de vidro, borda arco-íris, nomes
        # no menu lateral e o que o OK segurado abre.
        'ajustes_ux_tela.inc':[('OPC(AJ_MENU_TOPO), OPC(AJ_RAIL_MODERNA),','OPC(AJ_MENU_TOPO), OPC(AJ_MENU_NOMES), OPC(AJ_RAIL_MODERNA),'),
            ('OPC(AJ_VIDRO), OPC(AJ_VIDRO_CONTORNO),','OPC(AJ_VIDRO), OPC(AJ_VIDRO_TIPO), OPC(AJ_VIDRO_IRIS), OPC(AJ_VIDRO_CONTORNO),'),
            ('OPC(AJ_BORDA_FOCO), OPC(AJ_MENU_CARTAZ),','OPC(AJ_BORDA_FOCO), OPC(AJ_OK_SEGURAR), OPC(AJ_MENU_CARTAZ),')],
        'ajustes_ux_cenas.inc':[('case AJ_MENU_ORDEM_EDITAR: case AJ_INICIO_CONTEUDO:\n      o.marca','case AJ_MENU_ORDEM_EDITAR: case AJ_INICIO_CONTEUDO: case AJ_MENU_NOMES:\n      o.marca'),
            ('static void ajcCenaOpcao(int sec, int op) {','#include "bc_cenas.inc"\nstatic void ajcCenaOpcao(int sec, int op) {\n  if (bcCena(op)) return;')],
        'ajustes_ux_dados.inc':[('    case AJ_EP_TAMANHO: return "tamanho','    case AJ_VIDRO_TIPO: return "tipo vidro efeito fosco transparente claro desfocado liquid glass frosted clear blur material";\n    case AJ_VIDRO_IRIS: return "borda arco iris rainbow colorida lateral anel foco contorno vidro edge ring";\n    case AJ_MENU_NOMES: return "menu lateral nomes textos icones rotulos sidebar labels icons";\n    case AJ_OK_SEGURAR: return "segurar pressionar ok menu flutuante disco roda roleta sortear aleatorio categorias contexto hold long press roulette random";\n    case AJ_EP_TAMANHO: return "tamanho')],
        'ajustes_ux_interacao.inc':[('case AJ_VIDRO_QUALIDADE: return AJ_VIDRO;','case AJ_VIDRO_QUALIDADE: case AJ_VIDRO_TIPO: case AJ_VIDRO_IRIS: return AJ_VIDRO;\n    case AJ_MENU_NOMES: return AJ_MENU_TOPO;\n    case AJ_MENU_CARTAZ: return AJ_OK_SEGURAR;')],
        'ajustes_ux_visual.inc':[('    case AJ_INICIO_CONTEUDO: return','    case AJ_MENU_NOMES: return "aj_panel-left";\n    case AJ_VIDRO_TIPO: return "aj_droplet";\n    case AJ_VIDRO_IRIS: return "aj_sparkle";\n    case AJ_OK_SEGURAR: return "aj_mouse-pointer";\n    case AJ_INICIO_CONTEUDO: return')]}
    for f in src.glob('ajustes_ux*.inc'):
        t=f.read_text('utf8')
        for velho,novo in trocas.get(f.name,[]):
            assert velho in t,(f.name,velho); t=t.replace(velho,novo)
        (ajuda/f.name).write_text(t,'utf8',newline='\n')
    mods={}
    for abi,target in [('arm64-v8a','aarch64'),('armeabi-v7a','armv7a')]:
        prefix=f'lib/{abi}/'
        orig=Path(z.extract(prefix+'libmain.so',tmp))
        core=orig.with_name('libcore.so')
        sdl=Path(z.extract(prefix+'libSDL2.so',tmp))
        with orig.open('rb') as f:
            elf=ELFFile(f)
            ds=elf.get_section_by_name('.dynstr')
            offset=ds['sh_offset']+next(elf.get_section_by_name('.dynamic').iter_tags('DT_SONAME')).entry.d_val
            syms=elf.get_section_by_name('.dynsym')
            exports={s.name for s in syms.iter_symbols() if s.name.startswith('guia_')}
            imports={syms.get_symbol(r['r_info_sym']).name for sec in elf.iter_sections() if '.plt' in sec.name and 'rel' in sec.name for r in sec.iter_relocations()}
            assert {'guia_evento','guia_desenhar','guia_usa_preview','guia_atualizar','guia_preview_rect'} <= imports
        # Só muda o SONAME do núcleo. A biblioteca de entrada fornece as
        # funções de interface antes do núcleo na ordem de resolução do Android.
        data=bytearray(orig.read_bytes())
        assert data[offset:offset+11]==b'libmain.so\0'
        data[offset:offset+10]=b'libcore.so'
        core.write_bytes(data)
        # Cada arquivo compila à parte, alguns por vez; a ligação junta tudo.
        clang=['clang','--target='+target+'-linux-android24']
        objs=[tmp/f'{abi}-{f}.o' for f in FONTES]
        with ThreadPoolExecutor(max(2,(os.cpu_count() or 4)//2)) as fila:
            list(fila.map(lambda fo: run(*clang,'-c','-O2','-fPIC','-fvisibility=default','-fstack-protector-strong',
                '-DNV_ANDROID','-DNV_TOUCH_UI','-DNV_APK_LITE','-DNDEBUG','-D_FORTIFY_SOURCE=2',
                '-Wno-unused-result','-I',ajuda,'-I',here,'-I',includes,'-I',includes/'SDL2','-I',src,
                f'-DNV_VERSAO="{versao}"',here/fo[0],'-o',fo[1]),zip(FONTES,objs)))
        run(*clang,'-shared',*objs,core,sdl,'-lm','-ldl','-llog','-landroid','-lz','-lGLESv2','-lEGL',
            '-Wl,-soname,libmain.so,--no-undefined,--wrap=pthread_create,--wrap=fclose,--wrap=rename',
            '-Wl,-z,max-page-size=16384,-z,common-page-size=16384,-z,now,-z,relro','-s','-o',orig)
        with orig.open('rb') as f:
            elf=ELFFile(f)
            new={s.name for s in elf.get_section_by_name('.dynsym').iter_symbols() if s.name.startswith('guia_') and s['st_shndx']!='SHN_UNDEF'}
            assert exports==new, exports^new
            ui={s.name for s in elf.get_section_by_name('.dynsym').iter_symbols() if s['st_shndx']!='SHN_UNDEF'}
            needed={'spot_abrir_ajustes','spot_evento','spot_desenhar','home_evento','home_desenhar','menu_evento','perfilsel_desenhar','perfil_desenhar','botao_superficie','gfx_chrome','ajustes_menu_topo','agendaui_desenhar','agendaui_evento','detail_desenhar','detail_evento','reacao_evento','reacao_detalhe_dica','ctx_abrir','ctx_evento','ctx_atualizar','ctx_desenhar','ctxlista_tomar','__vsnprintf_chk','atualizacao_verificar','atualizacao_mostrar_se_houver','atualizacao_abrir','atualizacao_evento','atualizacao_desenhar','nf_texto','nf_norm100'}
            assert needed<=ui, needed-ui
            assert needed<=imports, needed-imports
            print(abi,'UI',len(ui),'símbolos,',len(ui & imports),'referenciados pelo núcleo')
            print(abi, len(new),'funções do guia, vínculo verificado')
        mods[prefix+'libmain.so']=orig
        mods[prefix+'libcore.so']=core
    trocadas=[]
    with zipfile.ZipFile(raw,'w') as out:
        for i in z.infolist():
            n=i.filename
            if n in mods or n in ['META-INF/CERT.SF','META-INF/CERT.RSA','META-INF/MANIFEST.MF']:continue
            data=z.read(i)
            if n in ['AndroidManifest.xml','resources.arsc']:
                data=data.replace('com.bestcine.tv'.encode('utf-16-le'),'br.bestcine.tvx'.encode('utf-16-le'))
                if n=='AndroidManifest.xml':
                    # Valor inteiro (tipo 0x10) do versionCode, que aparece uma vez só.
                    velho=struct.pack('<HBBI',8,0,0x10,codigo)
                    assert data.count(velho)==1, 'versionCode não encontrado no manifesto'
                    data=data.replace(velho,struct.pack('<HBBI',8,0,0x10,codigo*100+base['edicao']))
                if n=='resources.arsc':data=trocar_nome(data,b'BestCine TV',b'BestCine Prisma')
            imagem=MARCA.get(hashlib.sha256(data).hexdigest())
            if imagem:
                data=(here/'marca'/imagem).read_bytes(); trocadas.append(imagem)
            out.writestr(copy.copy(i),data)
        for n,p in mods.items():out.write(p,n,zipfile.ZIP_DEFLATED,6)
    assert sorted(trocadas)==sorted(MARCA.values()), ('O ícone ou a faixa do APK original mudou',trocadas)
    run('zipalign','-f','4',raw,aligned)
    run('java','-jar',signer,'sign','--key',key,'--cert',cert,'--v1-signing-enabled','true','--v4-signing-enabled','false','--out',dest,aligned)
    run('java','-jar',signer,'verify','--verbose',dest)
    run('zipalign','-c','4',dest)
    with zipfile.ZipFile(dest) as result:
        assert result.testzip() is None
        changes=[n for n in z.namelist() if not n.startswith('META-INF/') and z.read(n)!=result.read(n)]
        assert len(changes)==7,changes
        print('Alterados:', changes)
    print('Release: tag',f'v{versao}','com o arquivo',f'BestCine-Prisma-{versao}-android-tv.apk')
    print('SHA256',hashlib.sha256(dest.read_bytes()).hexdigest())
