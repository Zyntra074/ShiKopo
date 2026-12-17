# ShiKopo · Estudo da interface

**Recomendação.** Dar destaque ao que o usuário está ajustando. Reservar o violeta mais intenso para a ação principal, identificar a aba atual pela forma e pela cor e manter os controles alinhados à direita. Em janelas estreitas, dar à lista toda a largura disponível. A linha mais exigente é a primeira de **User**. Ela reúne o nome, duas ações, a engrenagem e um interruptor.

## O que existe nas cinco abas

A base é a [revisão a78936c](https://github.com/Zyntra074/ShiKopo/tree/a78936ccd2feef1a4478483a15f0b842c8190126/src/ui), anterior à reforma. As três capturas recebidas mostram Configs, Combate e User. Os números abaixo vêm dos cinco arquivos de [abas](../src/ui/tabs/). Cada chamada de construção conta uma vez, incluindo os controles das subjanelas. As opções criadas em tempo de execução e os botões internos de um mesmo componente ficam fora dessa conta.

| Aba | Grupos | Chamadas | Caso que mais exige do layout |
|---|---:|---:|---|
| Combate | 3 | 20 | Cinco listas editáveis. Os títulos se repetem em grupos diferentes. |
| User | 1 | 5 | Duas ações lado a lado e três seletores, um deles numa subjanela. |
| Visual | 3 | 18 | Seis controles deslizantes e uma combinação de interruptor com ajuste de valor. |
| Local | 4 | 7 | Diagramas de teclado e mouse, captura de tecla e campo de entrada. |
| Configs | 6 | 14 | A página mais longa em grupos. A última ação precisa permanecer alcançável. |
| **Total** | **17** | **64** | **O total de chamadas mede a composição do menu. A cobertura de cliques é uma medida separada.** |

## Onde a versão anterior perdia espaço

1. **Navegação.** Em [window](../src/ui/window.luau.inc), a janela móvel usava 70% da largura com barra lateral fixa de 170. Em 375 unidades úteis, sobravam apenas 92,5 antes das margens. A escolha da navegação deve depender da largura efetiva da janela, inclusive em dispositivos que aceitam toque e teclado.
2. **Linha com ações extras.** Em [GroupObj:Toggle](../src/ui/controls/group.luau.inc), a reserva de largura chegava a `78 + 78 + 92 + 10 = 258`. Com 280 disponíveis, o nome recebia 22. Mover as duas ações para uma segunda linha preserva o rótulo e separa os alvos de toque.
3. **Subjanelas.** Em [groups](../src/ui/groups.luau.inc), o painel de 360 era centralizado na tela. Com 320 disponíveis, as bordas passavam 20 de cada lado. Verificar a largura no momento de abrir, ao redimensionar e depois do arraste. A área rolável deve absorver a diferença de altura.
4. **Listas vazias.** “Nenhum ignorado” aparecia também em “Partes do Corpo”. Separar a ausência de itens adicionados da ausência de opções para adicionar. A mesma convenção deve valer nos [controles de grupo](../src/ui/controls/group.luau.inc) e [subgrupo](../src/ui/controls/subgroup.luau.inc).
5. **Identidade dos controles.** A chave de lista inclui o grupo e o rótulo. [Favoritos](../src/ui/favorites.luau.inc) usa nomes para reencontrar os controles registrados. Preservar essas chaves quando uma legenda mudar ou definir uma migração explícita.

## Referências e decisões

| Referência consultada | Aplicação ao ShiKopo |
|---|---|
| [Matcha, documentação comunitária de interface](https://huoadf.github.io/matcha-docs/ui-binding/) | A referência organiza seções em duas colunas e aproxima atalho e interruptor. Conservar essa proximidade. Uma divisão fixa em duas colunas comprimiria a linha de User e as listas de Combate. |
| [Workspace e Compacto, estudos locais](../prototypes/README.md) | O primeiro privilegia a barra lateral. O segundo libera largura com abas superiores. Usar a mesma hierarquia nos dois tamanhos evita aprender duas interfaces. Os oito destinos da demonstração HTML são uma proposta distinta das cinco abas reais. |
| [Final Fantasy XIV, edição do HUD](https://na.finalfantasyxiv.com/uiguide/know/know-hud/hud-layout.html) | O guia identifica o componente selecionado antes do arraste. Aplicar o princípio ao cabeçalho da janela que pode ser movida. Arrastar um controle de valor deve manter a janela imóvel. |
| [World of Warcraft, revisão do HUD de Dragonflight](https://news.blizzard.com/en-us/article/23841481/world-of-warcraft-dragonflight-hud-and-ui-revamp) | O HUD deixa a cena respirar e permite reposicionar componentes. Reservar o painel de favoritos para ações frequentes e evitar duplicar toda a navegação sobre o jogo. |
| [Linear, reforma da interface](https://linear.app/now/how-we-redesigned-the-linear-ui) | Alinhar títulos, texto e botões por eixos comuns. Conferir a aba mais vazia e a mais densa antes de fixar espaçamentos e contraste. |
| [Microsoft, NavigationView](https://learn.microsoft.com/en-us/windows/apps/develop/ui/controls/navigationview) | As cinco categorias encaixam no padrão de navegação superior. Em espaço amplo, manter os nomes legíveis na lateral. |
| [IBM Carbon, seletores](https://www.carbondesignsystem.com/building-blocks/core/components/dropdown/guidelines) | Manter o título quando o valor muda. Limitar a altura da lista e sinalizar a rolagem. A busca da aba e a seleção de um item são interações diferentes. |
| [Roblox, escala e restrições de tamanho](https://create.roblox.com/docs/ui/size-modifiers) | Escalar o conjunto também altera os descendentes. Conferir o tamanho efetivo do texto, dos ícones e dos alvos depois de qualquer ajuste de escala. |

Não foi possível autenticar uma captura pública da edição **Matcha Pro**. A fonte comunitária descreve a organização do Matcha. As cores, a tipografia e as medidas sugeridas aqui pertencem ao estudo do ShiKopo.

## Leitura do tema

A antiga dica de lista usava o cinza `#9696A0` com 50% de transparência sobre `#232328`. A mistura direta dos canais sRGB dá aproximadamente **2,38∶1**. A mesma cor opaca chega a **5,34∶1**. O primeiro ajuste é retirar a transparência do texto informativo.

Os pares propostos abaixo usam a [fórmula de luminância relativa da WCAG](https://www.w3.org/WAI/WCAG22/Understanding/contrast-minimum.html). A referência de 4,5∶1 para texto comum orienta a escolha das cores. São cálculos com valores opacos, sujeitos à composição e à rasterização no cliente.

| Uso | Primeiro plano | Fundo | Contraste |
|---|---|---|---:|
| Texto da linha | `#F4F5FC` | `#24293A` | 13,29∶1 |
| Dica de campo | `#BEC5DC` | `#33394F` | 6,64∶1 |
| Ação principal | `#F4F5FC` | `#7049CE` | 5,47∶1 |
| Destaque na seleção | `#BDAAFF` | `#373054` | 6,05∶1 |

Manter texto claro sobre o violeta escuro de ação. Branco sobre o lilás de destaque cai a 2,03∶1. No interruptor, a posição do indicador também comunica o estado.

## Critérios para a revisão visual

Esta matriz orienta os testes. Os resultados executados devem identificar o ambiente usado.

| Exercício | Critério de aceitação |
|---|---|
| Alternar entre as cinco abas e voltar à primeira | Uma página e uma seleção visíveis. O conteúdo acompanha a seleção, inclusive durante trocas rápidas. |
| Buscar um grupo, um controle repetido, um termo ausente e depois limpar | Resultados no grupo correto, mensagem de ausência e recuperação integral dos grupos. A busca preserva valores e favoritos. |
| Abrir listas com 0, 1 e 30 opções, adicionar, repetir, remover e reabrir | O último item é alcançável. Não há duplicação, seleção obsoleta nem sobreposição do botão de remover com o nome. |
| Abrir subjanela, fechar o menu, reabrir e alternar abas | O painel fechado deixa de interceptar cliques. O cabeçalho e o botão de fechar ficam acessíveis. |
| Arrastar a janela para os quatro cantos, mudar a orientação e reduzir a altura | Cabeçalho recuperável, nenhuma ação essencial fora da área útil e última linha acessível por rolagem. |
| Testar 320 × 568, 375 × 812, 812 × 375, 1024 × 768 e 1366 × 768 | Conferir especialmente a primeira linha de User, nomes longos, diagramas de Local, janela de favoritos e fim de Configs. |
| Medir alvos próximos após a escala final | Verificar centro, bordas e espaço até o vizinho. A [referência de 24 × 24 da WCAG](https://www.w3.org/WAI/WCAG22/Understanding/target-size-minimum.html) usa pixels CSS e prevê exceções de espaçamento. No Roblox, registrar as medidas efetivas e confirmar por toque. |

O simulador permite conferir propriedades, sinais e mudanças de estado. A leitura de glifos, o recorte final, o roteamento real de cliques entre camadas e a precisão do toque pedem inspeção no cliente.
