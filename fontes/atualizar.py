"""Consulta o BestCine TV original e junta as mudanças dele à edição Prisma.

    python atualizar.py              só consulta e escreve o relatório
    python atualizar.py --juntar     também aplica as mudanças nesta pasta

Precisa só do Python e do git. Saída: 0 nada novo, 10 há novidade,
2 a junção deixou conflitos para resolver, 1 erro.
"""
import argparse, hashlib, json, re, subprocess, sys, tempfile, urllib.request
from pathlib import Path

AQUI=Path(__file__).resolve().parent
IMAGENS=('.png','.jpg','.jpeg','.webp','.svg','.ttf','.otf')
# Só o que chega ao APK de Android interessa; o resto é de outras TVs ou documentação.
CAMINHOS=('src','android','assets','deploy/app','rust')
OUTRAS_TVS=re.compile(r'(^|/)(tizen|webos)|_(tizen|tpk|html5|webos)\b|/src/test/|^deploy/app/(appinfo|icon|splash)',re.I)
DESENHO=re.compile(r'\b(gfx|txt|botao|glem)_\w+\s*\(|_desenhar\b|\bTXT_\w+')

def git(repo,*args,ok=(0,)):
    r=subprocess.run(['git','-C',str(repo),*args],capture_output=True)
    if r.returncode not in ok:
        raise SystemExit(f"git {' '.join(args)}: {r.stderr.decode('utf8','replace')}")
    return r.stdout

def numero(tag):
    m=re.fullmatch(r'v?(\d+)\.(\d+)\.(\d+)',tag)
    return tuple(map(int,m.groups())) if m else None

def versao_nova(repo):
    tags=[t for t in git(repo,'tag').decode().split() if numero(t)]
    if not tags: raise SystemExit('O repositório original não tem versões marcadas.')
    return max(tags,key=numero)

def baixar_sha(url):
    h=hashlib.sha256()
    with urllib.request.urlopen(url,timeout=120) as r:
        while bloco:=r.read(1<<20): h.update(bloco)
    return h.hexdigest()

def lf(dados): return dados.replace(b'\r\n',b'\n')

def separar(repo,antes,depois,pasta):
    """Divide os arquivos mudados conforme o cuidado que cada um pede."""
    saida=git(repo,'diff','--no-renames','--name-only',antes,depois,'--',*CAMINHOS).decode().splitlines()
    grupos={'vidro':[],'conferir':[],'nucleo':[]}
    for arq in saida:
        if OUTRAS_TVS.search(arq): continue
        diff=git(repo,'diff','-U0',antes,depois,'--',arq).decode('utf8','replace')
        mudou='\n'.join(l for l in diff.splitlines() if l[:1] in '+-' and l[:3] not in ('+++','---'))
        if arq.startswith('src/') and (pasta/Path(arq).name).exists(): grupo='vidro'
        elif arq.startswith('src/ajustes_ux') or arq.lower().endswith(IMAGENS) or '/res/' in arq or arq.startswith('assets/') or DESENHO.search(mudou): grupo='conferir'
        else: grupo='nucleo'
        grupos[grupo].append(arq)
    return grupos

def juntar(repo,antes,depois,arquivos,pasta):
    """Junção de três pontas: original antigo, original novo e a versão daqui."""
    conflitos,feitos=[],[]
    with tempfile.TemporaryDirectory() as t:
        t=Path(t)
        for arq in arquivos:
            aqui=pasta/Path(arq).name
            versoes=[subprocess.run(['git','-C',str(repo),'show',f'{r}:{arq}'],capture_output=True) for r in (antes,depois)]
            if any(v.returncode for v in versoes):
                conflitos.append((arq,'criado ou removido no original'))
                continue
            for nome,dados in (('daqui',aqui.read_bytes()),('antes',versoes[0].stdout),('depois',versoes[1].stdout)):
                (t/nome).write_bytes(lf(dados))
            r=subprocess.run(['git','merge-file','-p','--diff3','-L','Vidro','-L','original '+antes,'-L','original '+depois,
                              str(t/'daqui'),str(t/'antes'),str(t/'depois')],capture_output=True)
            # O código de saída é o número de conflitos (até 127); acima disso é erro.
            if r.returncode<0 or r.returncode>127: raise SystemExit(f'{arq}: {r.stderr.decode()}')
            aqui.write_bytes(r.stdout)
            (conflitos if r.returncode else feitos).append((arq,f'{r.returncode} trecho(s) em conflito') if r.returncode else arq)
    return feitos,conflitos

def relatorio(repo,base,nova,commit,grupos,soltos,trocado):
    faixa=f"{base['commit']}..{commit}"
    linhas=[f"# BestCine original: {base['versao']} → {nova}",'']
    if trocado: linhas+=['O APK desta versão foi trocado no original sem mudar o número.','']
    linhas+=['## O que o autor registrou','']
    linhas+=[f'- {l}' for l in git(repo,'log','--no-merges','--format=%s',faixa).decode('utf8','replace').splitlines()] or ['- Nada.']
    titulos={'nucleo':'Funcionamento: vem pronto com o APK novo',
             'vidro':'Telas da edição Prisma: junção com revisão',
             'conferir':'Pode mudar o visual: conferir antes de aceitar'}
    for g,t in titulos.items():
        linhas+=['',f'## {t}','']+([f'- `{a}`' for a in grupos[g]] or ['- Nenhum arquivo.'])
    if soltos: linhas+=['','## Já no código, ainda sem versão publicada','']+[f'- {l}' for l in soltos]
    delicados=grupos['vidro']+grupos['conferir']
    if delicados:
        linhas+=['','## Trechos para revisar','','```diff',
                 git(repo,'diff',base['commit'],commit,'--',*delicados).decode('utf8','replace').rstrip(),'```']
    return '\n'.join(linhas)+'\n'

def main():
    p=argparse.ArgumentParser(description='Consulta e junta as mudanças do BestCine TV original.')
    p.add_argument('--juntar',action='store_true',help='aplica as mudanças nesta pasta')
    p.add_argument('--para',help='versão do original (padrão: a mais nova)')
    p.add_argument('--repo',type=Path,help='cópia local do original, para não baixar de novo')
    p.add_argument('--pasta',type=Path,default=AQUI,help='pasta dos fontes da edição Prisma')
    p.add_argument('--relatorio',type=Path,help='arquivo do relatório (padrão: tela)')
    a=p.parse_args()
    sys.stdout.reconfigure(encoding='utf8')
    arq_base=a.pasta/'base.json'
    base=json.loads(arq_base.read_text('utf8'))
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as t:
        repo=a.repo
        if not repo:
            repo=Path(t)/'original'
            subprocess.run(['git','clone','-q','--filter=blob:none',base['repositorio'],str(repo)],check=True)
        tag=a.para or versao_nova(repo)
        if not numero(tag): raise SystemExit(f'Versão inválida: {tag}')
        tag='v'+tag.lstrip('v'); nova=tag[1:]
        if numero(tag)<numero(base['versao']): raise SystemExit(f'{nova} é mais antiga que a base {base["versao"]}.')
        commit=git(repo,'rev-list','-n1',tag).decode().strip()
        soltos=[] if a.para else git(repo,'log','--no-merges','--format=%s',f'{commit}..HEAD').decode('utf8','replace').splitlines()
        # O autor pode republicar o APK sem mudar o número, então o arquivo também conta.
        url=f"{base['repositorio']}/releases/download/{tag}/{base['arquivo_apk']}"
        sha=baixar_sha(url)
        mesma=commit==base['commit']
        trocado=nova==base['versao'] and sha!=base['apk_sha256']
        if mesma and not trocado:
            print(f"Nada novo: a versão {nova} do original já é a base da edição Prisma.")
            for l in soltos: print('Ainda sem versão publicada:',l)
            return 0
        grupos=separar(repo,base['commit'],commit,a.pasta)
        texto=relatorio(repo,base,nova,commit,grupos,soltos,trocado)
        if a.relatorio: a.relatorio.write_text(texto,'utf8',newline='\n'); print('Relatório:',a.relatorio)
        else: print(texto)
        if not a.juntar: return 10
        feitos,conflitos=juntar(repo,base['commit'],commit,grupos['vidro'],a.pasta)
        base.update(versao=nova,edicao=1,commit=commit,apk_sha256=sha)
        arq_base.write_text(json.dumps(base,indent=2,ensure_ascii=False)+'\n','utf8',newline='\n')
        for f in feitos: print('Junção limpa:',f)
        for f,motivo in conflitos: print('CONFLITO:',f,'-',motivo)
        return 2 if conflitos else 10

if __name__=='__main__': sys.exit(main())
