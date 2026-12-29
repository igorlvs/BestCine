# BestCine TV Vidro

Edição do BestCine TV Lite 1.1.38 com acabamento de vidro, para Android TV ARM de 32 ou 64 bits, Android 7 ou mais recente. [Baixar o APK](BestCine-TV-Vidro-1.1.38.apk).

| Ficha do filme | Dar nota |
| --- | --- |
| ![Ficha do filme](capturas/ficha.jpg) | ![Folha de nota](capturas/nota.jpg) |
| **Mosaico** | **Agenda do mês** |
| ![Mosaico](capturas/mosaico.jpg) | ![Agenda do mês](capturas/agenda.jpg) |

## O que mudou

- **Ficha de filmes e séries**: sinopse e dados em um painel de vidro, botões com resposta de mola e o nome da ação ao lado do botão em foco. Frases, ficha de produção e detalhes também ganharam painéis.
- **Dar nota**: a estrela fica ao lado de Reproduzir. OK abre uma folha com cinco estrelas já em foco.
- **Perfis**: cartões quadrados de vidro, com transição entre eles.
- **Mosaico**: busca mais filmes no catálogo conforme você avança e não repete títulos. O desfoque cresce do centro para as bordas.
- **Agenda**: o mês divide a tela entre o calendário e os episódios do dia. A lista da semana continua como era.
- **Guia de TV**: canais em vidro. Jogos de hoje usa o mesmo player de prévia do guia.

## Controle remoto

- **Nota**: ← e → mudam meia estrela, 1 a 5 escolhem direto e OK salva. ↓ leva a Gostei, Mais ou menos, Não gostei e Remover nota. Depois de salvar, ← e OK desfazem. ↑ na ficha também abre a folha.
- **Mosaico**: na primeira área do Início, ↑ abre a barra superior. As setas percorrem os filmes, OK abre a ficha e Voltar retorna.
- **Guia**: pare em um canal por 600 ms para ver a prévia. OK abre em tela cheia e OK longo alterna favorito. O provedor pode contar a prévia como reprodução.
- **Agenda**: no mês, as setas mudam o dia. Em um dia vazio, OK vai ao episódio mais próximo.

Com animações reduzidas ou efeitos mínimos, o app troca os movimentos por mudanças simples.

## Instalação

O pacote `br.bestcine.tvx` é separado do BestCine oficial, com login e dados próprios. Instalar sobre a edição Vidro anterior mantém os dados. Atualizações oficiais não substituem esta edição. Não compartilhe a chave de assinatura.

## O que foi testado

Em um celular Android, por adb: ficha de filme e de série, folha de nota, perfis, Mosaico, Agenda, guia e prévia dos jogos. O salvamento da nota foi testado sem gravar na conta. Ainda falta testar em uma TV real.

## Reconstruir

A pasta [fontes](fontes/) tem os módulos alterados, os testes e a licença GPL v3. A base é a [revisão original 1.1.38](https://github.com/BestCine/BestCine-TV/tree/d5d7e7bb5943b56ce3d908f2c4fca2e8358985c0). O script confere o hash do APK original e mantém o núcleo, os serviços de conta e os reprodutores.

No Windows, use Python 3.12 com pyelftools e cryptography, Android NDK r27c com clang no PATH, JDK, Android Build Tools com zipalign e lib/apksigner.jar. Coloque os cabeçalhos SDL 2.30.9, SDL_image 2.8.2 e SDL_ttf 2.22.0 em includes/SDL2. A assinatura fica em `%LOCALAPPDATA%\BestCineGuiaLocal`. Em outro computador o script cria uma chave nova.

~~~powershell
python montar.py "C:\caminho\BestCineTV-android-lite-universal.apk" "C:\caminho\BestCine-TV\src" "C:\caminho\includes" "C:\caminho\Vidro.apk"
python testar.py zig cc -O1 -w
~~~

SHA-256 do APK: `dcff9d0bec6b357066d8b444325f5d945cd620bec778f6e4f8ee11a4bc354994`
