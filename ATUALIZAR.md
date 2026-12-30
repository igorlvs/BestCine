# Acompanhar o BestCine TV original

A edição Prisma é montada sobre uma versão do [BestCine TV original](https://github.com/BestCine/BestCine-TV). O arquivo [fontes/base.json](fontes/base.json) diz qual é. Quando sai uma versão nova, entram as correções de funcionamento. O visual da edição Prisma não muda.

## Consultar

~~~powershell
cd fontes
python atualizar.py --relatorio ..\novidades.md
~~~

O script precisa só do Python e do git. Ele compara o código e o APK publicado, então também percebe um APK trocado sem mudar o número. O relatório divide os arquivos em três grupos:

| Grupo | O que é | O que fazer |
| --- | --- | --- |
| Funcionamento | Player, rede, sincronização, P2P e outros serviços | Vem pronto no APK novo |
| Telas da edição Prisma | Arquivos do original que esta edição alterou | Juntar e revisar cada trecho |
| Pode mudar o visual | Imagens, textos de Ajustes e telas que ainda são as originais | Ler o trecho antes de aceitar |

A divisão é automática e serve de guia. Um arquivo do primeiro grupo ainda pode mudar algo na tela.

## Juntar

~~~powershell
python atualizar.py --juntar --relatorio ..\novidades.md
~~~

1. Faça a junção em um ramo separado. O script altera os fontes e o `base.json`.
2. Nos conflitos, mantenha o desenho da edição Prisma e traga só a correção de funcionamento. O `montar.py` recusa a montagem enquanto houver conflito.
3. Revise também as junções limpas. Descarte cor, medida, posição, texto ou animação que venha do original.
4. Se uma tela original mudou de visual, copie a versão antiga do arquivo para `fontes`, traga as correções dela e inclua o nome em `FONTES`, no `montar.py`.
5. Baixe o APK e o código da mesma versão, monte com o `montar.py` e rode o `testar.py`. A montagem confere o hash e a assinatura do autor original.
6. Teste no aparelho antes de substituir a versão principal.

O APK final precisa ser assinado com a chave guardada no computador do Igor. Com outra chave, o Android não instala por cima.

A montagem também funciona no Linux: defina `LOCALAPPDATA` com uma pasta para a chave e deixe o clang do NDK e o `zipalign` no PATH. Um APK montado assim serve só para conferir que tudo compila.

## Publicar para o app se atualizar

O app consulta a [release mais recente deste repositório](https://github.com/igorlvs/BestCine/releases/latest) ao abrir, a cada 6 horas e em Ajustes, no botão Procurar atualização. Ele baixa o APK, confere o SHA-256 que o GitHub calcula e abre o instalador da TV.

1. Em `fontes/base.json`, some 1 a `edicao` a cada release. Quando a base muda, o `atualizar.py` volta o número para 1. A versão fica `1.1.39.1`, `1.1.39.2` e assim por diante.
2. Monte o APK com a chave do Igor. O `montar.py` mostra no fim a tag e o nome do arquivo.
3. Troque o APK da raiz pelo novo, `BestCine-Prisma-1.1.39.1-android-tv.apk`. O final `-android-tv.apk` é obrigatório: é por ele que a TV acha o arquivo entre os de outras plataformas.
4. Escreva as novidades em `novidades.md`, em tópicos curtos, porque esse texto aparece no aviso da TV. O que vier depois de um título `## Notas` fica só no GitHub.
5. Atualize o link e o SHA-256 no `README.md` e envie tudo para o `main`.
6. Envie a tag: `git tag v1.1.39.1` e `git push origin v1.1.39.1`. O GitHub cria a release com o APK sozinho, pelo `.github/workflows/publicar.yml`.

Se criar a release à mão, não marque como rascunho nem pré-lançamento. O app não enxerga essas releases.

### TV e celular no mesmo repositório

Cada versão tem a própria tag, o próprio arquivo e o próprio aviso. A publicação de uma não aparece na outra.

| | TV | Celular |
| --- | --- | --- |
| Tag | `v1.1.39.1` | `celular-v1.1.39.1` |
| Arquivo | `BestCine-Prisma-1.1.39.1-android-tv.apk` | `BestCine-Prisma-1.1.39.1-android-celular.apk` |
| Novidades | `novidades.md` | `novidades-celular.md` |
| Marca Latest | Sempre | Nunca |
| O que o app consulta | `releases/latest` | `releases?per_page=100`, só as tags `celular-v` |

- **A marca Latest é da TV.** Todas as TVs instaladas consultam a release com essa marca. Se ela for para o celular, a TV deixa de achar a própria atualização até a marca voltar. O `publicar.yml` já cuida disso. À mão, desmarque "Set as the latest release" ao publicar a do celular.
- **O celular nunca consulta `releases/latest`**, porque ali está o APK da TV. Ele lista as releases, ignora rascunho e pré-lançamento, fica com as tags que começam com `celular-v`, compara o número depois desse prefixo e só aceita o arquivo que termina em `-android-celular.apk`.
- **O atualizador do app original de celular precisa de quatro ajustes**, em `features/updater`: apontar para este repositório; tirar a consulta anterior ao servidor do BestCine (`/api/app/releases`), que passa na frente do GitHub e pode oferecer o app original; aplicar o filtro acima em todos os canais; e aceitar versão com quatro números, porque o `VersionUtils` só entende três e trataria a `1.1.39.1` como inválida, sem avisar nada.
- O `versionCode` do celular também precisa subir a cada release, e a chave de assinatura precisa ser sempre a mesma. Sem isso, o Android recusa a instalação por cima.
- A tag precisa sair de um commit que já tenha este `publicar.yml`.
- Os números são independentes: a TV pode estar na 1.1.40.2 e o celular na 1.1.39.5.
- Uma plataforma nova segue o modelo do celular, com outro prefixo de tag e outro final de arquivo.
- O GitHub recusa arquivos com mais de 100 MB no repositório.

O aviso aparece sozinho uma vez por versão. As edições até a 1.1.38 ainda consultam o repositório original, então a primeira instalação de uma edição 1.1.39 é manual.

`fontes/formato.c` existe por causa do Android 7: lá, o `snprintf` do sistema para no primeiro acento ou símbolo do molde, e o texto some. O módulo resolve isso para o app inteiro, então não precisa evitar acentos nos moldes.

`fontes/atualizacao.c` e `fontes/notasfontes.c` são cópias do original com poucas linhas próprias, marcadas com `EDICAO PRISMA`. O segundo mantém a nota do TMDB em porcentagem, como já era.
