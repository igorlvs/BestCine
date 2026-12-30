# BestCine TV Vidro

Edição do BestCine TV Lite 1.1.38 com acabamento de vidro, para Android TV ARM de 32 ou 64 bits, Android 7 ou mais recente. [Baixar o APK](BestCine-TV-Vidro-1.1.38.apk).

| Ficha do filme | Dar nota |
| --- | --- |
| ![Ficha do filme](capturas/ficha.jpg) | ![Folha de nota](capturas/nota.jpg) |
| **Mosaico em tela cheia** | **Menu flutuante** |
| ![Mosaico em tela cheia](capturas/mosaico.jpg) | ![Menu flutuante](capturas/menu-flutuante.jpg) |
| **Roleta de categorias** | **Agenda do mês** |
| ![Roleta de categorias](capturas/roleta.jpg) | ![Agenda do mês](capturas/agenda.jpg) |

## O que mudou

- **Ficha de filmes e séries**: sinopse e dados em um painel de vidro, botões com resposta de mola e o nome da ação ao lado do botão em foco. Frases, ficha de produção e detalhes também ganharam painéis.
- **Dar nota**: a estrela fica ao lado de Reproduzir. OK abre uma folha com cinco estrelas já em foco.
- **Perfis**: cartões quadrados de vidro. O anel de foco anda de um perfil para o outro, e a tela deixou de ser redesenhada inteira a cada quadro.
- **Mosaico em tela cheia**: filmes e séries do catálogo do TMDB, sem repetir títulos e sem barras. Voltar traz o menu, no alto ou na lateral.
- **Menu flutuante**: segure OK em um filme ou série, na tela inicial ou no Mosaico, para assistir, pôr na lista, dar nota, marcar como visto, sortear ou abrir as categorias.
- **Roleta de categorias**: 24 categorias, como Terror, Dorama, Anime e Infantil, em uma roda de vidro. O centro sorteia um título dentro da categoria e do tipo escolhidos.
- **Menu lateral só com ícones**: opção em Ajustes. O nome aparece ao lado do ícone em foco.
- **Três tipos de vidro**: Fosco, Transparente e Desfocado, com amostras em Ajustes.
- **Borda arco-íris**: no item em foco, em todo o vidro ou desligada.
- **Mosaico mais leve**: cada título é desenhado de uma vez só, o fundo fica pronto numa imagem pequena e as capas chegam do centro para fora. Se a TV não acompanhar, os painéis perdem o vidro sozinhos.
- **Explorar saiu**: a aba deu lugar às categorias do Mosaico. O atalho "Explorar parecidos" da ficha saiu junto.
- **Agenda**: o mês divide a tela entre o calendário e os episódios do dia. A lista da semana continua como era.
- **Guia de TV**: canais em vidro. Jogos de hoje usa o mesmo player de prévia do guia.

## Controle remoto

- **Nota**: ← e → mudam meia estrela, 1 a 5 escolhem direto e OK salva. ↓ leva a Gostei, Mais ou menos, Não gostei e Remover nota. Depois de salvar, ← e OK desfazem. ↑ na ficha também abre a folha.
- **Mosaico**: as setas andam pelos títulos e OK abre a ficha. Voltar mostra o menu e, de novo, esconde. A tecla Menu do controle abre a roleta. O desfoque das bordas vem desligado e fica em Ajustes, Tela inicial.
- **Menu flutuante**: segure OK. As setas passam entre as ações, OK confirma e Voltar fecha. Em Ajustes, "Ao segurar OK" troca por abrir direto a roleta ou o menu clássico.
- **Roleta**: ← e → giram e o Mosaico já muda atrás dela. OK fica na categoria. ↓ vai ao centro, onde ← e → trocam filmes e séries e OK sorteia.
- **Guia**: pare em um canal por 600 ms para ver a prévia. OK abre em tela cheia e OK longo alterna favorito. O provedor pode contar a prévia como reprodução.
- **Agenda**: no mês, as setas mudam o dia. Em um dia vazio, OK vai ao episódio mais próximo.

Com animações reduzidas ou efeitos mínimos, o app troca os movimentos por mudanças simples.

## Instalação

O pacote `br.bestcine.tvx` é separado do BestCine oficial, com login e dados próprios. Instalar sobre a edição Vidro anterior mantém os dados. Atualizações oficiais não substituem esta edição. Não compartilhe a chave de assinatura.

## O que foi testado

Em um celular Android, por adb: Mosaico em tela cheia com o menu no alto e na lateral, menu flutuante na tela inicial e no Mosaico, roleta, sorteio, os três tipos de vidro, a borda arco-íris nas três opções e as três opções de "Ao segurar OK". O custo de desenho da tela de perfis caiu de cerca de 3,3 para 1,7 ms por quadro no celular.

No menu flutuante, Assistir, Minha lista, Dar nota e Já vi não foram confirmados até o fim, para não mexer na conta usada no teste. Esta versão ainda não foi medida em um Fire TV Stick.

## Reconstruir

A pasta [fontes](fontes/) tem os módulos alterados, os testes e a licença GPL v3. A base é a [revisão original 1.1.38](https://github.com/BestCine/BestCine-TV/tree/d5d7e7bb5943b56ce3d908f2c4fca2e8358985c0). O script confere o hash do APK original e mantém o núcleo, os serviços de conta e os reprodutores.

No Windows, use Python 3.12 com pyelftools e cryptography, Android NDK r27c com clang no PATH, JDK, Android Build Tools com zipalign e lib/apksigner.jar. Coloque os cabeçalhos SDL 2.30.9, SDL_image 2.8.2 e SDL_ttf 2.22.0 em includes/SDL2. A assinatura fica em `%LOCALAPPDATA%\BestCineGuiaLocal`. Em outro computador o script cria uma chave nova.

~~~powershell
python montar.py "C:\caminho\BestCineTV-android-lite-universal.apk" "C:\caminho\BestCine-TV\src" "C:\caminho\includes" "C:\caminho\Vidro.apk"
python testar.py zig cc -O1 -w
~~~

SHA-256 do APK: `c5f620c951751159da0b7494d2716ea4e2823efbe474d50fe6faffe96a5d790b`
