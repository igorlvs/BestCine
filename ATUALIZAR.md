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
