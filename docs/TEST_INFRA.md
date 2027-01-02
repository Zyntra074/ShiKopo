# Infraestrutura de testes — ShiKopo 2.28.3

[Resultados de 2.28.3](../reports/2.28.3-jogadores/). A integração verifica os dois modos de mira com um inimigo marcado, M2 pressionado antes de espectar, nova entrada durante o respawn e retorno pelo olho ou fechamento da janela. A ficha acompanha troca de equipe, cor e estado neutro. O teste de renomeação dispara o sinal de Name manualmente porque essa propriedade é um campo direto no simulador.

[Resultados de 2.28.2](../reports/2.28.2-saves/). A interface recebe uma listagem antiga após excluir o último perfil. O teste confere a remoção imediata, a reabertura do painel e a criação de outro perfil com o mesmo nome. A integração exclui o milésimo item sem listfiles e verifica a posição da rolagem e o último perfil restante.

[Resultados de 2.28.1](../reports/2.28.1-saves/). O teste de interface verifica cancelamento por edição, expiração em seis segundos e atualização da lista. A integração verifica falha e ausência de delfile, confirmação para outro nome, remoção de backup e temporário e preservação de outro perfil, dos ajustes rápidos e da sessão automática.

[Resultados dos saves](../reports/2.28.0-saves/). Os testes usam o sistema de arquivos em memória do simulador. Cobrem execução nova com a sessão ativa ou desligada, último ajuste ao fechar, ausência de escrita ociosa, mil perfis, seleção da última linha, restauração sem listfiles, favoritos, posições, atalhos, equipes e nomes transitórios. Exercitam gravação interrompida, recuperação do backup, configuração danificada e rejeição de caminhos inválidos. A suíte de interface clica em Salvar automaticamente, Saves, Salvar, Substituir e Carregar.

No cliente, arraste o minimapa, defina uma tecla e salve um perfil. Ative o salvamento automático, altere o zoom e aguarde mais de dois segundos. Execute o script novamente, compare o zoom e carregue o perfil. Confira a posição e a tecla em outra experiência.

[Resultados de 2.27.2](../reports/2.27.2-minimapa/). Com os personagens parados, o teste exige que a posição e a direção da seta permaneçam constantes ao girar a câmera. A versão 2.27.1 falhou ao girar 180°. Também são verificados o movimento independente dos personagens, a visão vertical e o retorno à rotação pela câmera ao fechar a galeria.

[Resultados de 2.27.1](../reports/2.27.1-minimapa/). O teste abre a galeria e aciona o olho. Confere terreno, desnível, posição e giro da seta em 13 ângulos de câmera por formato e estado da mira. Também cobre movimento, saída do alcance, morte local, reaparecimento do observado e fechamento da janela.

[Resultados de 2.27.0](../reports/2.27.0-creditos/). A suíte simula o serviço de perfis, o CDN e o registro de imagem local. Testa atualização de nome e foto, identidade incorreta, falha HTTP, pausa ao trocar de aba e descarte de opções antigas ao salvar. O teste de interface percorre as duas categorias de Visual. No cliente, abra Configs e verifique se a foto aparece junto ao nome e ao @ em Informações.

[Resultados de 2.26.1](../reports/2.26.1-visual/). A regressão envia a roda pelo sinal `InputChanged` sem invocar a ação da câmera. Na 2.26.0, o primeiro passo manteve o valor em 250 studs. Na 2.26.1, o valor caiu para 240. O teste também mede o deslocamento de um marcador, a largura de uma parede e o retorno ao alcance inicial. Outro caso entrega o mesmo evento às duas rotas para detectar passos duplicados. A galeria é medida com e sem Outline e em uma janela de 400 × 260 px.

No cliente Roblox, ajuste o alcance para 250 studs. Com o cursor no centro do mapa, role um passo para frente e outro para trás. Confira a sequência 250 → 240 → 250 no painel e se a câmera permanece parada. Repita fora do mapa para confirmar que a roda volta à câmera. A distribuição dos eventos do mouse no cliente real continua sem verificação.

[Resultados de 2.26.0](../reports/2.26.0-minimapa/). Quatro testes de integração simulam a roda sobre o mapa e fora dele, arraste nas bordas e cantos, limites, perda de foco, trava, salvamento, terreno e troca de classificação com desnível. O simulador invoca o callback da roda e verifica os retornos `Pass` e `Sink`. No cliente, confirme que a câmera só recebe a roda fora do minimapa e que o contorno destacado acompanha o cursor nos dois formatos.

[Resultados de 2.25.2](../reports/2.25.2-visual/). A regressão verifica as dimensões da seta local, os dois formatos do mapa, giro da câmera independente do corpo e visão vertical. A interface verifica a simetria do olho e a posição do botão. A rasterização final ainda depende do cliente Roblox.

[Resultados de 2.25.1](../reports/2.25.1-visual/). A integração testa o giro relativo entre corpo e câmera, os pontos de 5 px e a persistência da mira e do Outline. O teste de interface aciona os dois botões e verifica que a mira não altera o formato do minimapa.

[Minimapa](MINIMAPA.md) e [resultados da versão 2.25.0](../reports/2.25.0-minimapa/). A consulta de caixa no simulador testa a caixa alinhada ao mundo que envolve cada peça orientada. O recorte final usa o código Luau da distribuição.

[Relatórios da Galeria e do Outline](../reports/2.24.0-galeria/). O teste de regressão coloca um membro em movimento em dois modelos sintéticos. Um usa Motor6D e o outro AnimationConstraint. Ele verifica posição e orientação de repouso, solda de acessório em sentido inverso, preservação da origem e independência das câmeras. A suíte de interface verifica busca, perfil, ícones e marcações.

Para validar no cliente, abra o Outline local durante uma corrida. Selecione na galeria alguém que esteja andando. Observe os braços e pernas durante uma volta completa de 20 segundos. Arraste um dos modelos e confirme que só a câmera desse visor responde. Troque a seleção, aguarde o respawn e feche a galeria. Confira as miniaturas, os acessórios e a câmera da partida. Repita com R6 e R15. Rigs personalizados que alteram diretamente os offsets de repouso podem exigir validação específica.

Revisão de 01/01/2027. As metas anteriores de uma arquitetura modular futura foram substituídas pela descrição dos testes realmente existentes.

O teste de interrupção mantém as animações pendentes para verificar cancelamento, restauração da escala e direção das abas. O simulador não mede a fluidez no cliente.

A suíte completa está publicada em [tests/](../tests/). [Resultados de 2.23.0](../reports/2.23.0-noclip/) com 114 testes de integração, 67 controles e 8 atalhos na interface. Evidências da versão 2.22.0: [reports/2.22.0-walkfling/](../reports/2.22.0-walkfling/). A validação de 2.19.0 permanece em [reports/2.19.0-partes/](../reports/2.19.0-partes/). A validação de 2.18.5 permanece em [reports/2.18.5-painel/](../reports/2.18.5-painel/). A troca de marca está registrada em reports/2026-10-25-shikopo/. A pasta reports/2026-10-25 conserva a validação histórica da versão 2.1.0.

## Ambiente

- Python 3.12.
- Lupa 2.8 / Lua 5.5 somente nas suítes antigas.
- Luau 0.744 para compilação e integração do script real, sem converter continue.
- Ferramentas oficiais instaláveis por tests/setup_luau.py no Windows, com versão e SHA-256 fixados.

## Executar

~~~powershell
python -m pip install -r requirements-dev.txt
python tests/setup_luau.py
python tools/build.py --check
python tests/run_all.py
~~~

LUAU_BIN e LUAU_COMPILER permitem usar instalações existentes. Se o compilador não estiver disponível, a validação falha explicitamente; não aprova por substituição textual.

run_all.py grava logs e results.json em .test-results, ou na pasta passada por --output. Ele também verifica a sintaxe Python e confere a distribuição contra src/manifest.txt. Os fragmentos compartilham escopo e são compilados juntos em ShiKopo.lua. Os simuladores ficam em tests/mocks/ e os cenários em tests/integration/.

## Visibilidade da Outline

A integração alterna Menu e Minimizar em seis ciclos. Confere ocultação durante a abertura, descarte do modelo ao fechar, redimensionamento com o painel oculto, preferência preservada, contagem de conexões e reabertura sem duplicação.

## Reconexão

O simulador fornece o conteúdo completo da distribuição ao sistema de arquivos virtual. Dois testes cobrem o botão Reconectar, duas sessões sucessivas, destino incorreto, clique repetido, opção desligada, arquivo antigo, fila recusada e nova tentativa após TeleportInitFailed. A fila e os dados da viagem são simulados. Não há conexão a um servidor real.

## Cores de equipe

A integração verifica um time único, dois jogadores de equipes distintas, troca de time, alteração de TeamColor, neutralidade, remoção da equipe e prévia do avatar. A interface verifica o aviso ao passar o mouse, o fechamento do seletor e o bloqueio das três paletas. Salvar e carregar preserva a cor fixa e o estado RGB.

## Câmera e cursor

O simulador interpola posição e orientação em CFrame.Lerp. A integração verifica a direção da câmera durante 18 quadros e exige zero falhas no runtime. Treze cenários de cursor registram comandos simulados após interrupção, morte, troca de personagem e saída do FOV. Um caso separado cobre a interpolação de meia volta.

## Partes do corpo e Random Parts

A integração cobre a seleção das seis regiões do boneco no AimbotCore: com todas marcadas, escolhe a parte visível mais próxima do centro da mira; desmarcar a mais próxima passa para a seguinte; marcar apenas uma região limita o alvo a ela; R15 usa subpartes da região (UpperTorso/LowerTorso, LeftHand etc.); sem regiões marcadas ou sem partes visíveis no FOV, a câmera não se move. O teste de Random Parts marca 3 regiões com 1, 3 e 4 partes R6/R15 e simula 180 s a 60 Hz com semente fixa: cada região deve ficar entre 28% e 39% dos quadros, mostrando divisão igual por região e não por subparte; ao desligar durante o uso, a parte sorteada dá lugar à parte marcada mais próxima, e religar volta a sortear. Outro caso verifica validação, SetBodyParts inválido, salvar/carregar (inclusive seleção vazia) e configuração antiga sem aimbotBodyParts.

## Fling walkfling

A integração liga e desliga Fling pelo ConfigManager e controla RunService.Heartbeat, RenderStepped e Stepped no relógio virtual. Os casos conferem: início desligado e ausência dos jobs Fling, FlingRestore e FlingFlip; velocidade inicial preservada antes do primeiro Heartbeat; pulso (velocidade × 50000 + (0, 50000, 0)) somente no HumanoidRootPart; restauração da velocidade no RenderStepped; acréscimo vertical alternado de +0,1 e −0,1 no Stepped; pulsos repetidos sem acúmulo; ausência de listener de Touched e de alterações em CanCollide, Massless, CustomPhysicalProperties, BodyAngularVelocity existente ou partes novas e soltas.

Também verificam o root ancorado sem pulso, personagem ausente ou morto, pausa na morte e retomada com vida ou respawn, troca de personagem restaurando a velocidade do root anterior, fallback para Torso sem HumanoidRootPart, restauração da velocidade base ao desligar e no Destroy do runtime, persistência ao salvar/carregar e rejeição de valor inválido.

O mock mantém o suporte a PhysicalProperties, Massless e CustomPhysicalProperties usado pelos testes das versões anteriores. O simulador não executa física, replicação nem posse de rede. O teste confirma chamadas, propriedades e agenda no mock; não comprova que o pulso lançará outro jogador no Roblox real.

## Suítes presentes

| Suíte | Casos | Alcance |
|---|---:|---|
| run_tests.py | 18 | Tipos, instâncias, serviços e primitivas do mock |
| test_challenger_m1.py | 36 | Matemática, câmera, eventos e verificador |
| test_challenger_probe.py | 20 | JSON, arquivos virtuais e desenhos |
| test_challenger_v2_deep.py | 10 | Limites e estresse do mock |
| test_syntax_regressions.py | 7 | Continue fora de loop, strings, tipos Luau, erros e compilador ausente |
| test_hub.py + test_cases.lua | 112 | Programa completo, recursos, configurações, ciclos de vida e limites de trabalho |

Os 203 casos da tabela são complementados por dois testes de montagem e pela suíte de interface. O verificador nativo compila cinco arquivos Lua/Luau.

### Interface

`python tests/test_hub.py --ui` executa [test_ui.lua](../tests/integration/test_ui.lua) no simulador. A suíte enumera os objetos com listeners de clique, dispara os sinais, confere os estados e falha se algum botão inicial ficar sem exercício. A contagem de botões dinâmicos mede os objetos acionados durante os cenários. A suíte também verifica os três botões da barra superior, a ausência do player e o áudio automático de abertura, a ordem entre janelas e a interrupção de um arraste. A suíte confere a visibilidade do cursor no fim do número e na seleção, a edição e o preenchimento das 11 barras, limites, entradas inválidas, cancelamento com Esc, captura e cancelamento de teclas, seleção das listas e sincronização de Favoritos. O simulador aplica os destinos das animações imediatamente. A verificação de geometria calcula dimensões e posições declaradas sem rasterizar fontes.

A suíte confere a troca de extensões durante a animação, a altura das listas, o arraste, o encaixe nas bordas e a remoção de atalhos após salvar e carregar. A simulação não reproduz a prioridade do menu nativo do Roblox sobre Esc. Os 66 controles persistidos são visitados; na extensão do boneco, o teste clica nas seis regiões, compara cores marcada/desmarcada, valida listas inválidas e restaura a seleção por Set. Na aba User, a suíte confere que a categoria se chama Fling, que Anti-Fling e Fling ficam nela com Fling logo abaixo e que a categoria antiga não existe.

A integração simula início no mudo, aumento posterior do volume, acesso restrito a MasterVolume, carregamento curto e tardio e relógio da faixa parado.

O teste de inicialização cobre -2147483648, zero, 480, 144, 240, leitura ausente, primeiro clique e saída do jogador.

A integração da Outline com o ESP verifica a centralização e a largura de 60% da altura durante o giro até o perfil, nomes fixos em 12 e cores independentes, vida parcial e após respawn, traçador, prioridade do item equipado e limite de nove itens.

O teste Outline verifica a rotação a 60 e 120 FPS, reinício da espera ao mover o mouse, retorno suave após quatro segundos e passagem vertical pelo cabeçalho. Também fornece dimensões simuladas para o modelo e verifica distância da câmera, cópia, troca de acessórios, respawn, passagem nos dois eixos, redução e falta de espaço. A renderização de roupas, malhas e iluminação precisa de inspeção no cliente Roblox.

A regressão de leitura nil confere o texto de sucesso, simula 780 eventos por segundo e verifica a restauração manual e no encerramento. Com apenas 60 ou 240 eventos por segundo e delta informado de 1/780 s, a opção deve desligar.

O teste de FPS simula APIs ausentes, escrita ignorada, limite de 240, retirada do limite, leitura tardia, alternativa de 480 FPS, cancelamento, amostras de 60, 240 e 300 FPS, persistência e restauração. Esses testes não medem desempenho no cliente.

A suíte de interface verifica a passagem horizontal do contador nos dois sentidos, folga de 8 px, limites, perda de foco, soltura do botão e redimensionamento durante o arraste.

O simulador injeta intervalos de renderização e latências conhecidas e confere textos, cores, falhas de leitura, posição em nove resoluções e visibilidade ao minimizar.

A busca global é exercitada nas cinco páginas com nomes alternativos, termos combinados, erros de digitação, uso de controles nos resultados e restauração da página.

A suíte injeta alturas diferentes nos 19 grupos e confere nove resoluções, de 568 × 320 a 1920 × 1080. Também confere a margem direita inicial e a altura constante ao filtrar nas cinco abas. Verifica as cinco páginas pela posição dos grupos e altura da coluna mais longa. As outras 19 áreas de rolagem usam UIListLayout e recebem eventos de crescimento e redução.

O serviço GuiService simulado recebe áreas livres sintéticas. Os testes conferem o posicionamento da barra em 1919 × 1079, o deslocamento lateral e o retorno para baixo dos botões nativos quando falta espaço. Também conferem a altura das listas vazias e do painel. Nas cinco listas múltiplas, a suíte verifica cor, ordem, reabertura, desmarcação e restauração por código.

A revisão da 2.6.1 inclui interrupção de captura e de arraste, favoritos com entradas antigas, restauração do tamanho do painel e 100 trocas de aba. Em 20 ciclos, a suíte compara as contagens de InputBegan, InputEnded, InputChanged e WindowFocusReleased. Esse teste não mede o consumo de memória do cliente.

O teste de sobreposição injeta limites de janela e envia o mesmo pressionamento às duas camadas em ordens diferentes. Verifica a posição das janelas, a ordem de ZIndex e o fim do arraste. O simulador não executa a distribuição nativa dos eventos do cliente Roblox.

O simulador define GuiButton.Selected como booleano. A suíte verifica o marcador SelectionMark após cada escolha e ao reabrir a lista. Nos três perfis de desempenho, também compara o campo com o perfil aplicado.

A abertura é verificada a 60 Hz e 30 Hz simulados. Os testes cobrem a sequência das abas, o avanço até 100%, a abertura automática e o cancelamento ao encerrar durante a animação. Os tweens são aplicados instantaneamente no simulador.

O teste da interface verifica SoundId, início em 13 segundos, subida de 10% a 30%, redução após a abertura do painel, saída final a partir de 16,5 segundos e descarte aos 19 segundos. O simulador não reproduz áudio real.

## Integração

test_hub.py concatena o mock, a extensão de tempo virtual e o **fonte original integral** dentro de um programa temporário. Executa esse programa no interpretador Luau real. Não reescreve continue, strings ou fluxo de controle.

mock_scheduler.lua fornece agendamento determinístico, cancelamento, entrada sintética, consultas espaciais e contadores. Chamadas de rede são bloqueadas. O mock registra erros de callbacks e tarefas, para que um pcall interno não os esconda dos testes.

Cobertura funcional inclui:

- identidade ShiKopo na interface, notificações, estado e arquivos;
- importação de configuração/favoritos/backup da marca anterior, prioridade dos arquivos atuais e falha de escrita;
- substituição da instância anterior e proteção para versões sem limpeza;
- bootstrap, ausência de Drawing e falha de serviço;
- execução duplicada, remoção de interface e encerramento;
- cursor, escopo de alvos, FOV e cache de amizade;
- partes do corpo do Aimbot, Random Parts, proximidade, R15 e persistência da seleção;
- Fling walkfling: pulso de AssemblyLinearVelocity, restauração, alternância vertical, pausas, respawn, troca de personagem e limpeza;
- restauração de colisões, hitbox e Shift Lock;
- frequência de recursos em clientes simulados de 60 e 144 Hz;
- ESP sob demanda e limite de inventário;
- consultas de mapa vazio, orçamento de estruturas e cancelamento;
- cliques, teclado/mouse, foco e reativação rápida;
- roundtrip de opções, atalhos e listas;
- formato legado, backup, tipos inválidos e rollback;
- 50 alternâncias de recursos e reconstruções de favoritos;
- efeito decorativo prolongado sem acúmulo de conexões concluídas.

Não foi calculado percentual de cobertura por linha ou branch.

## Benchmark

~~~powershell
python tests/benchmark_hub.py --before CAMINHO_DO_ORIGINAL --after ShiKopo.lua --luau CAMINHO_DO_LUAU --output benchmark.json
~~~

São cenários determinísticos de 10 s a 60 quadros/s, com semente fixa. Medem callbacks, desenhos, tarefas e consultas, não FPS nem tempo de execução do cliente Roblox.

O contador de chamadas de rede da versão antiga indica tentativa bloqueada pelo mock, sem acesso real ao GitHub durante a simulação. Tarefas pendentes incluem tweens simulados; não devem ser interpretadas como contagem de threads do cliente real.

## Limites

O simulador não reproduz toda a API Roblox, física, replicação, permissões de executores ou eventuais bloqueios de jogo. A compilação prova validade sintática para a versão usada, sem provar compatibilidade integral com todas as versões do cliente.

