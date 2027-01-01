# Estado real do ShiKopo — 2.21.0

Estrutura atualizada em 01/01/2027.

## Arquitetura implementada

Os fontes em [src](../src/) são montados por [tools/build.py](../tools/build.py) em um único arquivo, [ShiKopo.lua](../ShiKopo.lua). A ordem preserva o escopo local de Bootstrap e a inicialização do runtime.

O runtime compartilhado possui:

- propriedade e encerramento de conexões, tarefas, desenhos e interfaces;
- jobs dinâmicos com frequência por função e perfil de desempenho;
- limpeza de falha de bootstrap e substituição de outra instância desta revisão;
- lista de jogadores invalidada por eventos e cache de amizade;
- normalização de teclado/mouse e tratamento de foco;
- erros limitados e diagnóstico opcional de custo;
- registro dos 14 blocos em Runtime.Modules para integração/diagnóstico.

O estado acessível fica em getgenv().ShiKopoRuntime enquanto ativo. ShiKopoLoaded só é marcado após a conclusão do bootstrap. A compatibilidade com a marca anterior fica restrita à limpeza da instância anterior e à importação de arquivos. Não são usados contratos Services/Modules antigos como se já existissem.

## Blocos

MouseUnlocker, RespawnCore, Flight, FlingCore, TeamManager, AimbotCore, KillAuraCore, HitboxExpand, AutoShotCore, AutoClickerCore, ESPCore, HighAlertCore, MinimapCore e FreeShiftLockCore.

A interface e o ConfigManager ficam no mesmo arquivo. O HUD de desktop usa teclado e mouse com navegação horizontal. Existem cinco abas, 19 grupos e 66 controles persistidos, além de atalhos e tecla de cursor.

## Voo

[Flight](../src/modules/player/flight.luau.inc) usa LinearVelocity e AlignOrientation no HumanoidRootPart. A orientação segue a câmera, inclusive em repouso. O deslocamento usa LookVector e RightVector da mesma câmera, com normalização nas diagonais. A velocidade base em studs/s é arredondada de 65 × 2^((nível − 50)/25). Shift dobra o resultado. O módulo usa o tempo de simulação em segundos para suavizar apenas o módulo da velocidade enquanto há movimento. O atalho e os controles flightEnabled e flightLevel são registrados em User.

## Fling (método do Infinite Yield)

[FlingCore](../src/modules/player/fling.luau.inc) fica em User → Fling, abaixo de Anti-Fling, e persiste em flingEnabled. O mecanismo reproduz o comando fling do [DarkNetworks/Infinite-Yield](https://github.com/DarkNetworks/Infinite-Yield) (latest.lua 5.9.3). Ao ativar com o personagem local vivo, todas as BaseParts descendentes recebem CustomPhysicalProperties = PhysicalProperties.new(math.huge, 0.3, 0.5), o noclip é reaplicado a cada passo do job e as partes diretas recebem CanCollide = false, Massless = true e AssemblyLinearVelocity = Vector3.zero. Após 0,1 s, é criado um BodyAngularVelocity chamado ShiKopoFlingSpin no HumanoidRootPart (ou Torso/UpperTorso) com AngularVelocity = (0, 99999, 0), MaxTorque = (0, math.huge, 0) e P = math.huge. O giro alterna 0,2 s ligado e 0,1 s desligado, repetidamente.

O job usa RunService.Stepped e acompanha partes novas do avatar, aplicando o noclip e guardando os valores originais na primeira vez que cada parte é vista. Diferente do Infinite Yield, que restaura padrões fixos no unfling, o ShiKopo guarda CustomPhysicalProperties (inclusive nil), CanCollide e Massless e restaura os valores anteriores ao desligar, morrer, trocar de personagem ou encerrar o runtime. Apenas o BodyAngularVelocity criado pelo Fling é destruído; outros BodyAngularVelocity do avatar são preservados. Anti-Fling e Fling não compartilham estado.

O Fling é somente cliente e não usa script de servidor nem RemoteEvent. No Roblox real, o avatar gira com densidade infinita e sem colisão e o contato com outro jogador depende da física e da posse de rede do cliente; a eficácia não foi verificada em jogo. O simulador confirma chamadas, propriedades, agenda e ciclo de vida, não a física nem a replicação.

## Partes do corpo e Random Parts

Em [aimbot.luau.inc](../src/modules/combat/aimbot.luau.inc), bodyRegions mapeia as seis regiões do boneco para as partes R6/R15: Cabeça = Head; Torso = Torso, UpperTorso e LowerTorso; Braço direito/esquerdo = Right/Left Arm e subpartes R15; Perna direita/esquerda = Right/Left Leg e subpartes R15. O AimbotCore começa com todas as regiões marcadas e expõe GetBodyPartNames, GetBodyParts, SetBodyParts, SetBodyPartEnabled, IsBodyPartSelected e ValidateBodyParts. Alterar a seleção descarta o alvo atual e força nova aquisição.

Sem Random Parts, choosePart considera apenas as regiões marcadas, ordena as partes visíveis dentro do FOV pela distância em pixels até o centro da mira e usa a primeira visível. Com Random Parts, cada região marcada que tenha ao menos uma parte visível no FOV participa uma única vez do sorteio por math.random(1, n); dentro da região escolhida, usa-se a parte visível mais próxima da mira. A troca de parte ocorre entre 0,15 s e 0,4 s enquanto o gatilho está pressionado. Trocar Random Parts durante o uso descarta a parte atual e reaplica a regra no quadro seguinte: desligar passa para a parte marcada mais próxima e religar volta a sortear. Sem regiões marcadas ou sem parte visível no FOV, nenhum alvo é adquirido.

A seleção é persistida em aimbotBodyParts pelo ConfigManager; configurações antigas sem essa chave preservam a seleção atual. O painel lateral de 184 px (FigurePreview em [groups.luau.inc](../src/ui/groups.luau.inc)) pinta as regiões conforme o estado do AimbotCore e mostra a quantidade marcada ou a divisão percentual com Random Parts ligado.

## Fundação visual

Em [config.luau.inc](../src/ui/config.luau.inc), Style define os papéis de texto, as medidas e as paletas. Use Style.paint para propriedades que alternam entre uma cor temática e uma neutra. A troca atualiza as propriedades registradas em uma tabela de chaves fracas. As transições de 150 ms animam posição, transparência ou rotação, evitando que uma animação restaure a cor anterior.

O seletor uiTheme usa o mesmo esquema de configurações. Os ícones das abas são segmentos locais em uma área de 18 × 18.

## Janelas e barra superior

O módulo src/ui/avatar_overlay.luau.inc desenha sobre a prévia com as opções do ESP. Usa a altura projetada dos oito cantos do modelo, mantém a largura em 60% da altura durante o giro e reserva espaço para nome e inventário. A vida vem do personagem local em jogo. A barra mostra até nove ferramentas com prioridade para as equipadas e atualização a cada meio segundo. As marcações são atualizadas até 60 vezes por segundo.

A prévia em src/ui/avatar_preview.luau.inc usa ViewportFrame e WorldModel com câmera orbital de FOV vertical de 26 graus. O modelo gira em sentido horário a 18 graus por segundo visto de cima. O arraste manual limita a elevação a ±45 graus. Depois de quatro segundos sem movimento manual, a inclinação volta a zero em meio segundo e o giro automático acelera gradualmente. Um clone local sem scripts nem ferramentas preserva os acessórios. A câmera usa as dimensões da caixa do modelo e a proporção 160 × 220. O posicionamento considera janelas visíveis do ScreenGui do Hub, reserva o topo e escolhe entre 100%, 85% e 70%. O próximo frame só recalcula a posição se a geometria mudar. A prévia não rastreia interfaces de outros scripts ou do jogo.

As opções performanceMeter e fpsUnlock ficam em Configs → Desempenho. A segunda usa getfpscap e setfpscap quando disponíveis. Ao iniciar, preserva limites positivos até 240 FPS e solicita 240 para valores ausentes, inválidos ou acima do teto. Também tenta restaurar o limite ao receber PlayerRemoving do jogador local. Após solicitar zero, o Hub aguarda 0,5 s se a leitura não confirmar a mudança. Se necessário, tenta 480 quando o limite anterior é menor. A leitura precisa indicar zero ou um limite acima de 240 e maior que o original. Se o limite inicial for de até 240 e a chamada não falhar, uma média acima de 240 também é aceita quando a leitura fica indisponível ou repete o valor anterior. FPSCheck conta eventos RenderStepped durante três segundos medidos por os.clock(), inclusive com o contador oculto. A contagem não comprova apresentação física no monitor. O aviso e o console compartilham a mesma conclusão e omitem o limite quando a consulta retorna nil. A restauração preserva alterações de limite feitas por terceiros.

O contador começa à esquerda da barra quando há espaço. O arraste mantém o centro vertical e guarda a distância horizontal durante a sessão. Se o espaço reservado pelo Roblox for insuficiente dos dois lados, a barra e o contador descem juntos.

O contador de 178 × 26 usa RenderStepped para dividir os quadros pelo tempo acumulado a cada 0,25 s. A leitura de [GetNetworkPing](https://create.roblox.com/docs/reference/engine/classes/Player#GetNetworkPing) do jogador local já inclui ida e volta. A conversão de segundos para milissegundos usa o fator 1000. As cores seguem os valores arredondados. FPS abaixo de 30 fica vermelho, de 30 a 59 laranja e a partir de 60 verde. O ping fica verde até 49 ms, amarelo de 50 a 99 ms, laranja de 100 a 149 ms e vermelho a partir de 150 ms. Acima de 9999 ms aparece 9999+.

Music consulta MasterVolume uma vez. Se detectar zero, pula a vinheta. Se o acesso for restrito, o áudio segue o mixer do Roblox e pode ser ouvido pelo tempo restante caso o volume volte durante a abertura. O Hub não altera o volume geral nem aguarda o fim do mudo.

O módulo ui/music.luau.inc cria o Sound antes da montagem do HUD. O trecho de 13 a 19 segundos do ativo 126967842691483 acompanha o tempo desde a abertura. MusicExit descarta a faixa se o carregamento atingir 1,5 s. Se ficar pronta antes disso, o ponto inicial avança pelo tempo já transcorrido. A saída começa aos 16,5 segundos da faixa e substitui a transição de volume do painel. O primeiro limite atingido entre 19 segundos da faixa e seis segundos desde a abertura encerra o som.

A função Window.Reveal inicia a apresentação após a montagem dos controles. A barra mede uma etapa por aba organizada e uma etapa de conclusão. A contagem inclui botões e caixas de texto nas páginas. A silhueta fornecida foi amostrada em uma grade de 64 px e codificada em retângulos, com enquadramento mais fechado no cabeçalho.

[window.luau.inc](../src/ui/window.luau.inc) reserva a camada de base para Main. A função desk.accepts verifica se outra janela visível acima cobre o ponto do clique. Durante o arraste, só a janela que iniciou a operação pode receber o foco pelo mouse. A posição da barra considera [GuiService.TopbarInset](https://create.roblox.com/docs/reference/engine/classes/GuiService#TopbarInset). Com espaço suficiente, a margem superior é de até 10 px. Se a faixa livre for pequena demais, a barra desce para evitar os controles nativos. Ao mudar a resolução, as janelas movidas são limitadas à nova área e as demais voltam à posição padrão. As posições duram pela sessão.

A [barra superior](../src/ui/window_toggle.luau.inc) usa os ícones locais e as cores do tema ativo. A barra de 130 × 30 exibe Menu, Favoritos, Buscar e Jogadores. Configs permanece na navegação horizontal. Fechar a janela principal fecha diálogos associados e preserva Favoritos.

## Componentes visuais

[components.luau.inc](../src/ui/components.luau.inc) reúne os desenhos e estados usados pelos controles principais, pelas subjanelas e por Favoritos. O menu continua responsável pelos valores e pela persistência. As listas consultam o valor do controle para atualizar o marcador SelectionMark ao criar opções, abrir a lista ou atualizar o campo.

O seletor de mouse compartilha a animação e o encaixe de Destinos. A área de 110 × 108 recebe a escolha de M1 ou M2 enquanto a captura de teclado continua ativa.

A Outline só monta o modelo do avatar enquanto o painel principal está visível e avatarPreviewEnabled está ativo. Fechar o painel libera o modelo e as conexões de renderização sem alterar o ajuste.

A opção espTeamColors usa TeamManager.GetValidTeam e a cor da equipe ativa para Box, nomes, linhas e prévia local. O indicador de vida e o inventário mantêm as cores funcionais. A ausência de equipe válida resulta em branco. A opção começa desligada.

A versão 2.21.0 usa Roboto regular nos controles e Gotham Medium nos títulos. Cada grupo tem uma única superfície. A linha de 1 px indica a aba ativa. As caixas de 14 px preservam a área de clique do botão e os três pontos abrem os ajustes. Style.caption mantém o nome anterior disponível para o filtro enquanto o controle existir.

As janelas entram em até 200 ms com UIScale. As abas se deslocam 12 px no sentido da navegação e as listas deslizam 4 px em 160 ms. A troca de visibilidade é imediata. O fechamento interrompe a entrada e restaura a geometria. Arrastar ou redimensionar também encerra a transição da janela. A barra superior continua visível ao minimizar.

O menu Favoritar usa a posição do mouse em pixels da tela. A janela tenta alinhar o centro da estrela ao eixo horizontal do clique e abre 6 px abaixo ou acima do ponteiro, respeitando as bordas. A área de 36 × 36 px escurece ao passar o mouse.

Os sliders mantêm uma área de entrada de 24 px e um trilho de 6 px. O único arraste ativo usa os limites reais do trilho, inclusive sob UIScale. Um indicador de 2 × 14 px mostra o cursor após o último dígito, fora do recorte do campo, enquanto há foco e nenhuma seleção. O campo numérico preserva a posição do cursor ao receber foco, sem fundo nem contorno. O preenchimento contínuo e o campo numérico usam o mesmo valor após a aplicação dos limites. A perda de foco cancela o arraste.

## Organização das páginas

[window.luau.inc](../src/ui/window.luau.inc) abre o painel a 16 px da direita. A largura é de 456 px e a altura acompanha 84% da tela, limitada pelo espaço disponível e pelo máximo de 700 px. Quando não cabem 456 × 416 px mais as margens, UIScale reduz o painel. O cabeçalho e as abas permanecem visíveis ao rolar.

Em [groups.luau.inc](../src/ui/groups.luau.inc), o segundo argumento de Group escolhe a coluna. A primeira é o padrão. TabObj.Layout recalcula posições e extensão vertical ao redimensionar, filtrar ou expandir conteúdo. Cada grupo mantém a coluna atribuída. A busca usa uma coluna de resultados e move temporariamente os grupos originais para Results. A página de origem fica no cabeçalho do grupo. Ao sair, a busca restaura os controles e a rolagem de cada página. Em User, o olho de TP abre Destino com os seletores de jogador, equipe e posição.

[drawer.luau.inc](../src/ui/drawer.luau.inc) compartilha uma área de 232 px entre quatro extensões. Cada grupo conserva os controles e as chaves de persistência. A extensão anterior recua em 140 ms e a próxima aparece em 210 ms. O painel cresce até a altura do menu e passa a rolar. Se necessário, a interface reduz a escala ou abre à direita.

O painel externo usa um Frame com os dois cantos livres arredondados em 10 px. O ScrollingFrame transparente fica recuado dentro dele. Apenas o canto superior do HUD e do cabeçalho em contato com a extensão fica reto enquanto ela está aberta. O ícone é uma adaptação local de [Eye Fill](https://icons.getbootstrap.com/icons/eye-fill/), com a licença MIT do Bootstrap Icons incluída no código.

O clique direito no campo de atalho aplica Unbound diretamente. A área de Favoritos termina antes do campo. Durante a edição de teclas, ContextActionService solicita a captura de Esc e Backspace. A ação é liberada ao finalizar a edição. O valor Unbound representa remoção explícita. Configurações anteriores sem esse campo preservam o atalho atual.

## Situação das ações

| Ação | Estado |
|---|---|
| Recuperação do bootstrap e encerramento central | Implementado e testado no simulador |
| Correções funcionais da auditoria | Implementadas nos caminhos cobertos pelos testes |
| Trabalho sob demanda e limites de atualização | Implementado e comparado por contadores |
| Persistência com validação, backup e rollback | Implementado e testado |
| Fling no método do Infinite Yield (somente cliente) | Implementado e testado no simulador; física e replicação para outros clientes dependem do jogo e da posse de rede e não foram verificadas em jogo real |
| Remover execução remota da animação | Concluído |
| Reexecução após teleporte | Usa uma cópia local compatível e o identificador da viagem. Mantém a opção na chegada e depende do suporte à fila no destino |
| Testes nativos Luau e integração completa | [Validação do HUD e do programa](../reports/2.21.0-fling/) |
| Refatorar para arquivos modules/ e ui/ | Implementado em src/modules e src/ui |
| Medição de FPS, física e permissões em jogo real | Não realizada |
| Confirmar origem e licença | Pendente de informação do autor |
| Publicação em GitHub | Zyntra074/ShiKopo, branch main |

## Manutenção

Validar sintaxe com Luau nativo e executar tests/run_all.py após mudanças funcionais. Comparações do simulador são evidência de trabalho/ciclo de vida, sem substituir perfil de desempenho no cliente real.

Por solicitação explícita do proprietário em 25/10/2026, GitHub é a fonte oficial do script e cada alteração concluída e validada deve ser publicada em Zyntra074/ShiKopo, main. As orientações antigas para outro repositório foram substituídas. Cópias locais são temporárias para preparação e testes. A suíte completa está em tests/ e as evidências da versão atual em reports/2.21.0-fling/. A validação de 2.19.0 permanece em reports/2.19.0-partes/. A validação de 2.18.5 permanece em reports/2.18.5-painel/. A pasta reports/2026-10-25-shikopo preserva a troca de marca. A pasta reports/2026-10-25 conserva a entrega histórica.

