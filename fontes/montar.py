"""Monta a edição Vidro a partir do APK Lite universal e do código GPL da versão em base.json."""
from concurrent.futures import ThreadPoolExecutor
import copy, json, os, re, sys, tempfile, subprocess, hashlib, zipfile, shutil
from pathlib import Path
from elftools.elf.elffile import ELFFile
from datetime import datetime, timedelta, timezone
from cryptography import x509
from cryptography.hazmat.primitives import hashes, serialization as ser
from cryptography.hazmat.primitives.asymmetric import rsa

FONTES=('guia.c','home.c','menu.c','perfil.c','perfilsel.c','botoes.c','gfx.c','ajustes.c','agendaui.c','detail.c','reacao.c')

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
        'ajustes_ux_secoes.inc':[('"Explorar", AJ_MENU_EXPLORAR','"Mosaico", -1'),('"Buscar", "Explorar"','"Buscar", "Mosaico"')]}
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
                '-Wno-unused-result','-I',ajuda,'-I',includes,'-I',includes/'SDL2','-I',src,
                f'-DNV_VERSAO="{base["versao"]}"',here/fo[0],'-o',fo[1]),zip(FONTES,objs)))
        run(*clang,'-shared',*objs,core,sdl,'-lm','-ldl','-llog','-landroid','-lz','-lGLESv2','-lEGL',
            '-Wl,-soname,libmain.so,--no-undefined,--wrap=pthread_create,--wrap=fclose,--wrap=rename',
            '-Wl,-z,max-page-size=16384,-z,common-page-size=16384,-z,now,-z,relro','-s','-o',orig)
        with orig.open('rb') as f:
            elf=ELFFile(f)
            new={s.name for s in elf.get_section_by_name('.dynsym').iter_symbols() if s.name.startswith('guia_') and s['st_shndx']!='SHN_UNDEF'}
            assert exports==new, exports^new
            ui={s.name for s in elf.get_section_by_name('.dynsym').iter_symbols() if s['st_shndx']!='SHN_UNDEF'}
            needed={'home_evento','home_desenhar','menu_evento','perfilsel_desenhar','perfil_desenhar','botao_superficie','gfx_chrome','ajustes_menu_topo','agendaui_desenhar','agendaui_evento','detail_desenhar','detail_evento','reacao_evento','reacao_detalhe_dica'}
            assert needed<=ui, needed-ui
            assert needed<=imports, needed-imports
            print(abi,'UI',len(ui),'símbolos,',len(ui & imports),'referenciados pelo núcleo')
            print(abi, len(new),'funções do guia, vínculo verificado')
        mods[prefix+'libmain.so']=orig
        mods[prefix+'libcore.so']=core
    with zipfile.ZipFile(raw,'w') as out:
        for i in z.infolist():
            n=i.filename
            if n in mods or n in ['META-INF/CERT.SF','META-INF/CERT.RSA','META-INF/MANIFEST.MF']:continue
            data=z.read(i)
            if n in ['AndroidManifest.xml','resources.arsc']:
                data=data.replace('com.bestcine.tv'.encode('utf-16-le'),'br.bestcine.tvx'.encode('utf-16-le'))
                if n=='resources.arsc':data=data.replace(b'BestCine TV',b'BC TV Vidro')
            out.writestr(copy.copy(i),data)
        for n,p in mods.items():out.write(p,n,zipfile.ZIP_DEFLATED,6)
    run('zipalign','-f','4',raw,aligned)
    run('java','-jar',signer,'sign','--key',key,'--cert',cert,'--v1-signing-enabled','true','--v4-signing-enabled','false','--out',dest,aligned)
    run('java','-jar',signer,'verify','--verbose',dest)
    run('zipalign','-c','4',dest)
    with zipfile.ZipFile(dest) as result:
        assert result.testzip() is None
        changes=[n for n in z.namelist() if not n.startswith('META-INF/') and z.read(n)!=result.read(n)]
        assert len(changes)==4,changes
        print('Alterados:', changes)
    print('SHA256',hashlib.sha256(dest.read_bytes()).hexdigest())
