---
name: BestCine Prisma
description: Navegação por controle remoto sobre a arte do catálogo.
colors:
  gelo: "#EBF7FF"
  perola: "#F3F2EF"
  tinta: "#121316"
  noite: "#070A15"
  nevoa: "#BFCDE2"
  marinho: "#172439"
  menta: "#A0E4D9"
  branco: "#F8FAFF"
typography:
  corpo:
    fontFamily: "Inter Display"
    fontSize: "25px"
    fontWeight: 500
rounded:
  perfil: "38px"
  canal: "19px"
  acao: "20px"
  aba: "24px"
spacing:
  trilha: "6px"
  abas: "2px"
  grade: "16px"
components:
  aba:
    textColor: "{colors.perola}"
    typography: "{typography.corpo}"
    rounded: "{rounded.aba}"
    height: "48px"
    padding: "0px 17px"
  aba-foco:
    backgroundColor: "{colors.gelo}"
    textColor: "{colors.tinta}"
  perfil:
    rounded: "{rounded.perfil}"
  filme-foco:
    size: "266px"
  buscar:
    width: "174px"
    height: "60px"
    backgroundColor: "{colors.marinho}"
    textColor: "{colors.branco}"
    rounded: "{rounded.acao}"
  canal:
    width: "250px"
    height: "193px"
    rounded: "{rounded.canal}"
    textColor: "{colors.branco}"
---

# Design System: BestCine Prisma

## Overview
**Direção visual — Vidro sobre a tela**

A Home abre com o destaque e as fileiras do servidor. A barra de vidro flutua sobre a arte e recua quando o foco desce para o catálogo.

O Mosaico ocupa a tela de ponta a ponta, sem barras. O menu só aparece com Voltar. As capas passam pelo centro, onde o filme em foco ganha um aro claro. O título fica abaixo, sobre uma placa escura.

**Características principais**
- Vidro grafite com reflexos perolados.
- Foco legível à distância, inclusive sobre cenas claras.
- Capas circulares em fileiras alternadas.

## Colors
**Gelo** marca o foco da barra com texto em **tinta**. Os outros rótulos usam **pérola**. No Mosaico, **noite** recebe luz lavanda e pêssego, e **névoa** identifica os metadados. No guia, **branco** sobre **marinho** identifica ações e **menta** indica progresso. Os valores do OpenGL estão arredondados para RGB de 8 bits.

## Typography
Inter Display é a referência do APK. Respeite a família e a escala do perfil. Use `TXT_TITULO1` para a pergunta de entrada, `TXT_TITULO3` para o filme e `TXT_BODY` para abas e metadados. Meça cada rótulo antes de cortar. Preserve o logotipo do destaque quando disponível.

## Layout
Medidas em pixels lógicos, com referência de 1920 × 1080. Alinhe avatar à esquerda, abas ao centro e relógio à direita. A barra de 60 px reduz o espaço lateral de cada aba até 9 px antes de cortar texto.

No Mosaico, multiplique as medidas por `min(altura / 1080, largura / 1060)`. O foco fica a 50% da largura e 49% da altura. Os centros distam 274 px na horizontal e 245 px na vertical. Desloque as fileiras alternadas em meia coluna e recorte as extremidades na borda da TV.

| Filmes disponíveis | Fileiras |
| --- | --- |
| 1 a 8 | 1 |
| 9 a 14 | 3 |
| 15 ou mais | 5 |

## Elevation & Depth
A barra projeta sombra preta a 34%, com deslocamento vertical de 10 px e desfoque de 30 px. A luz vem do alto. Sem desfoque, mantenha a base escura. Com efeitos mínimos, preserve o aro de foco mesmo sem o brilho.

## Shapes
Use círculos para os filmes do Mosaico, quadrados de cantos arredondados para perfis, cápsulas para abas e cantos arredondados para placas. No Mosaico, a capa comum mede até 232 px. A selecionada cresce e recebe um aro claro de 5 px com separação escura.

## Components
- **Menu horizontal** — Mosaico vem logo após Início. A aba atual recebe azul a 24% de opacidade. A cápsula opaca acompanha o controle.
- **Perfis** — Centralize avatar, nome e indicação de PIN. Mostre a placa de vidro quando o avatar tiver pelo menos 120 px e o intervalo for de 22 px ou mais. Em falha de carga, ofereça nova tentativa com OK.
- **Menu lateral** — Cápsula estreita de vidro, só com ícones. O nome aparece numa etiqueta ao lado do ícone em foco. A barra antiga, que abre com os nomes, continua como opção.
- **Mosaico** — Sem arte, mostre o título no círculo. OK abre a ficha, segurar OK abre o menu flutuante e Voltar pede o menu do app. Uma cápsula no alto diz a categoria e o tipo ao entrar, ao trocar e com o menu aberto. As dicas de tecla somem após 9 segundos. O desfoque das bordas é opcional e vem desligado.
- **Menu flutuante** — Nasce do título e fica sobre ele. O título ocupa o centro e as seis ações formam um hexágono de botões de 109 px. O nome da ação em foco fica embaixo. Na tela inicial, uma cápsula leva ao menu completo.
- **Menu em disco** — Segunda forma do menu de segurar OK, opcional. Sete gomos claros em volta de um miolo de 276 px. O gomo em foco ganha espaço dos vizinhos, escurece e recebe a borda arco-íris. As opções abrem em um anel de fora, e a borda passa para elas. O miolo é vidro liso e transparente, com um fio claro na borda, sem brilho nem íris: o arco-íris é só da opção em foco. Ele diz o que o OK faz. Em Categorias, a roleta abre em volta do disco. O título fica embaixo.
- **Roleta** — Meia roda de vidro saindo da borda de baixo. A fatia do alto sobe 40 px e fica iridescente, com texto escuro. O miolo sorteia, e o tipo (filmes, séries ou os dois) fica sempre em uma cápsula com setas desenhadas. A categoria só é aplicada depois de 0,6 s sem girar.
- **Tipos de vidro** — Fosco: desfoque forte e borda fina de luz. Transparente: pouco desfoque, lente nas bordas e aro claro. Desfocado: desfoque liso, sem lente nem brilho.
- **Borda arco-íris** — Anel que dispersa a luz, com trechos escuros e brilho leve. Por padrão, só no item em foco. Desligada, volta o aro gelo.
- **Identidade** — O símbolo BC fica em vidro escuro com a borda arco-íris. Na arte de abertura, a tela é o prisma: a luz branca entra de um lado e sai em arco-íris do outro. Use essa imagem uma vez por página.
- **Ficha do título** — Sinopse e dados em um painel de vidro. O botão em foco usa a cor de realce do usuário, e o nome da ação aparece ao lado.
- **Nota** — Estrela ao lado de Reproduzir. A folha abre no centro com as cinco estrelas em foco. Depois de salvar, o foco vai para Fechar.
- **Agenda do mês** — Calendário à esquerda e episódios do dia à direita.
- **Guia de TV** — Distribua os canais em três colunas (quatro em telas mais largas que 16∶9) com a prévia de 672 × 378 px à direita. Mostre progresso quando houver horários. Buscar e Atualizar recebem contorno branco em foco.

## Do's and Don'ts
### Do
- **Mantenha** o filme central estável durante o movimento ambiente.
- **Pause** o movimento por 1,1 s após trocar de filme. Com cinco fileiras, as duas externas deslizam em sentidos opostos.

### Don't
- **Não mova** as fileiras automaticamente com animações reduzidas ou efeitos mínimos.
- **Não use** apenas o brilho para indicar o foco.
