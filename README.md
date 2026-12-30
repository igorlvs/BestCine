<p align="center">
  <img src="capturas/abertura.webp" alt="BestCine Prisma: a tela do Mosaico recebe um feixe de luz branca e o devolve em arco-íris" width="100%">
</p>

<p align="center">
  <a href="https://github.com/igorlvs/BestCine/raw/main/BestCine-Prisma-1.1.38.apk"><img src="capturas/baixar.png" alt="Baixar o APK" width="260"></a>
</p>

<p align="center">
  Android TV e Fire TV com processador ARM, Android 7 ou mais recente.<br>
  <a href="#instalar">Como instalar</a> &nbsp;&nbsp; <a href="#no-controle-remoto">Controle remoto</a> &nbsp;&nbsp; <a href="#para-quem-quer-montar">Código e montagem</a>
</p>

O BestCine Prisma é uma edição do [BestCine TV Lite](https://github.com/BestCine/BestCine-TV) em que os menus viraram vidro e o item em foco ganha uma borda de arco-íris. Conta, guia de TV, controle dos pais e reprodutores são os do app original.

## Mosaico em tela cheia

Filmes e séries do catálogo do TMDB em uma parede que continua para todos os lados, sem repetir títulos. Nenhuma barra fica na frente: o menu só aparece quando você aperta Voltar, no alto ou na lateral, como preferir.

<p align="center">
  <img src="capturas/demonstracao.webp" alt="Vídeo curto: o foco anda pelo Mosaico, o menu flutuante abre sobre um filme e a roleta troca a categoria para Comédia" width="100%">
</p>

## Segure OK em qualquer título

O menu flutuante nasce em cima da capa. Dali você assiste, guarda na lista, dá nota, marca como visto ou pede um título sorteado. Funciona no Mosaico e na tela inicial.

<p align="center"><img src="capturas/menu-flutuante.webp" alt="Menu flutuante de vidro com seis ações em volta da capa" width="100%"></p>

## Roleta de categorias

São 24 categorias, de Terror a Dorama, em uma roda que sai da borda de baixo. O Mosaico muda atrás dela enquanto você gira. Sem ideia do que ver? O centro da roda sorteia dentro da categoria escolhida.

<p align="center"><img src="capturas/roleta.webp" alt="Roleta de vidro com a fatia Tudo colorida no alto e o botão Sortear um título no centro" width="100%"></p>

## As outras telas

<table>
  <tr>
    <td width="50%"><img src="capturas/ficha.webp" alt="Ficha do filme Ray Gunn com sinopse em um painel de vidro"><br><b>Ficha</b><br>A arte ocupa a tela, e a sinopse fica em um painel de vidro.</td>
    <td width="50%"><img src="capturas/nota.webp" alt="Folha de nota com quatro de cinco estrelas marcadas"><br><b>Nota</b><br>Cinco estrelas, com meia estrela pelas setas. Dá para desfazer.</td>
  </tr>
  <tr>
    <td width="50%"><img src="capturas/inicio.webp" alt="Tela inicial com as fileiras Filmes Populares e Séries Populares"><br><b>Início</b><br>As fileiras de sempre, com o foco em arco-íris.</td>
    <td width="50%"><img src="capturas/agenda.webp" alt="Agenda do mês com o calendário à esquerda e o episódio do dia à direita"><br><b>Agenda</b><br>O calendário do mês ao lado dos episódios do dia.</td>
  </tr>
</table>

Os perfis viraram cartões quadrados, e Jogos de hoje, no Guia de TV, agora tem o mesmo player de prévia dos canais.

## Ajuste o vidro ao seu gosto

| Em Ajustes | Opções |
| --- | --- |
| Tipo de vidro | Fosco, Transparente ou Desfocado |
| Borda arco-íris | No item em foco, Em todo o vidro ou Desligada |
| Posição do menu | No topo ou Na lateral |
| Nomes no menu lateral | Só no item em foco, Nunca ou Sempre |
| Ao segurar OK | Menu flutuante, Roleta de categorias ou Menu clássico |

O desfoque nas bordas do Mosaico também é opcional e vem desligado. Com animações reduzidas ou efeitos mínimos, os movimentos dão lugar a trocas simples. Se a TV não acompanhar o Mosaico, os painéis dele perdem o vidro sozinhos.

## No controle remoto

| Onde | O que fazer |
| --- | --- |
| Mosaico | As setas andam, OK abre a ficha e Voltar mostra ou esconde o menu. |
| Menu flutuante | Segure OK para abrir. As setas trocam a ação, OK confirma e Voltar fecha. |
| Roleta | ← e → giram e OK fica na categoria. ↓ vai ao centro, onde ← e → alternam filmes e séries e OK sorteia. |
| Nota | ← e → mudam meia estrela, 1 a 5 escolhem direto e OK salva. ↓ leva a Gostei, Mais ou menos e Não gostei. |
| Guia de TV | A tecla Menu abre o guia. Pare em um canal para ver a prévia, OK abre em tela cheia e OK longo marca como favorito. |
| Agenda | No mês, as setas mudam o dia. Em um dia vazio, OK vai ao episódio mais próximo. |

O provedor pode contar a prévia de um canal como reprodução.

## Instalar

1. [Baixe o APK](https://github.com/igorlvs/BestCine/raw/main/BestCine-Prisma-1.1.38.apk) e abra o arquivo no aparelho.
2. Autorize a instalação de fontes desconhecidas, se o sistema pedir.
3. Entre com a sua conta.

Quem já usa a edição Vidro pode instalar por cima e manter os dados. O Prisma fica ao lado do BestCine oficial, com login próprio, e as atualizações oficiais não o substituem.

SHA-256 do APK: `51a2f625db4fc474a11bc3afd6beadd4cf625af39c211ecdca64b631bbdc5b78`

## Para quem quer montar

<details>
<summary>O que foi testado</summary>

Em um celular Android, por adb: Mosaico com o menu no alto e na lateral, menu flutuante, roleta, sorteio, os três tipos de vidro, a borda arco-íris e as opções de "Ao segurar OK". As imagens desta página vieram desse celular. O desenho da tela de perfis caiu de cerca de 3,3 para 1,7 ms por quadro.

No menu flutuante, Assistir, Minha lista, Dar nota e Já vi não foram confirmados até o fim, para não mexer na conta usada no teste. Esta versão ainda não foi medida em um Fire TV Stick.

</details>

<details>
<summary>Reconstruir o APK</summary>

A pasta [fontes](fontes/) tem os módulos alterados, os testes e a licença GPL v3. A base é a [revisão original 1.1.38](https://github.com/BestCine/BestCine-TV/tree/d5d7e7bb5943b56ce3d908f2c4fca2e8358985c0). O script confere o hash do APK original e mantém o núcleo, os serviços de conta e os reprodutores.

No Windows, use Python 3.12 com pyelftools e cryptography, Android NDK r27c com clang no PATH, JDK, Android Build Tools com zipalign e lib/apksigner.jar. Coloque os cabeçalhos SDL 2.30.9, SDL_image 2.8.2 e SDL_ttf 2.22.0 em includes/SDL2. A assinatura fica em `%LOCALAPPDATA%\BestCineGuiaLocal`. Em outro computador o script cria uma chave nova. Não compartilhe a chave de assinatura.

~~~powershell
python montar.py "C:\caminho\BestCineTV-android-lite-universal.apk" "C:\caminho\BestCine-TV\src" "C:\caminho\includes" "C:\caminho\Prisma.apk"
python testar.py zig cc -O1 -w
~~~

</details>

O [DESIGN.md](DESIGN.md) reúne as regras visuais, e o [ATUALIZAR.md](ATUALIZAR.md) explica como acompanhar as versões do BestCine original. Licença [GPL v3](LICENSE).
