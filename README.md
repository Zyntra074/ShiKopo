# ShiKopo 2.7.9

## Interface para desktop

O ShiKopo usa teclado e mouse. As cinco abas ficam abaixo do cabeçalho. O painel vertical abre à direita com duas colunas e rolagem compartilhada. Use Centralizar ou arraste o cabeçalho para reposicioná-lo. Na aba User, procure Alvo e TP Time no grupo Destino. O arquivo de distribuição continua sendo [ShiKopo.lua](ShiKopo.lua).

- **Abertura automática** mostra a aba em organização, a quantidade acumulada de botões e campos nas páginas e o progresso das etapas. O painel abre sozinho. Use Right Shift para alternar sua visibilidade.
- **Seleção múltipla** permite marcar e desmarcar nomes diretamente. Os selecionados ficam em rosa no topo. Clique novamente no campo para recolher a lista.
- **Barra superior** mostra seis ícones. Passe o mouse sobre um deles para ver o nome. A altura permanece estável ao abrir listas, filtrar ou trocar de aba.
- **Configs → Aparência → Tema** aplica Iris (violeta), Jade (verde) ou Rosa na hora. Salve a configuração para guardar a escolha. Perfis antigos continuam válidos.
- **Filtrar nesta aba** encontra grupos pelo título ou pelos controles, inclusive os das engrenagens. Aceita termos sem acento. Trocar de aba limpa a pesquisa. Se a busca ficar vazia, use **Limpar filtro** para recuperar a lista.
- **Menu** e **Minimizar** deixam a barra disponível ao ocultar a janela. **Right Shift** oculta ou restaura o menu junto com a barra. Favoritos pode permanecer aberto.
- **Buscar** abre o menu e posiciona o cursor no filtro da aba atual. **Configs** abre diretamente as configurações.
- **Centralizar** recupera as posições das janelas sem alterar o tamanho escolhido para Favoritos. Arraste pelo cabeçalho para reposicionar. As janelas flutuantes ficam acima do menu. Clique na parte visível de uma delas para trazê-la à frente.
- **Favoritos** abre o painel de acesso rápido, também disponível em Configs → Acessibilidade. Clique com o botão direito no nome de um interruptor e use a estrela. O contador mostra os itens disponíveis. Arraste pelo nome para reordenar.
- **Listas** destacam a seleção ao abrir. Nos controles deslizantes, o marcador acompanha o valor exibido.
- **Atalhos** mostram nomes abreviados e uma linha colorida durante a captura. Escape, troca de aba e perda de foco cancelam a captura. A tecla de soltar o cursor aceita apenas teclado.

Consulte o [estudo visual](docs/PESQUISA_HUD.md) e os [resultados dos testes](reports/2.7.9-fade/). O [protótipo HTML](prototypes/README.md) preserva os estudos anteriores.

## Arquivo principal

O arquivo principal agora é **[ShiKopo.lua](ShiKopo.lua)**, anteriormente chamado RespawnHUD.lua. Atualize referências e links que ainda apontem para o nome anterior. Para reexecução após teleporte, use uma cópia atualizada em `ShiKopo/ShiKopo.lua`.

## Nome e arquivos anteriores

O hub agora se chama **ShiKopo**, incluindo menu, notificações e diagnóstico. As novas configurações e favoritos ficam em `ShiKopo/`. Quando há arquivos em `DreeZyHub/` e o destino ainda não existe, a inicialização copia `Config.json`, `Config.json.bak` e `Favorites.json` sem remover os originais. Os arquivos novos têm prioridade; o carregamento de configurações continua manual. Falhas na importação são registradas no diagnóstico.

A cópia de reexecução após teleporte deve ser atualizada pelo usuário em `ShiKopo/ShiKopo.lua`; código antigo não é importado automaticamente.

## Música opcional

A nota musical abre o player de [Lennsko - panzerknacker.wav](https://www.youtube.com/watch?v=BM2_5PA5D_8). A cada execução o volume da faixa começa em 100% e diminui para 15% em 3,5 s quando o HUD aparece. Os botões ajustam cinco pontos por clique. Fechar o cartão mantém a reprodução em loop.

O repositório não distribui áudio. O player procura ShiKopo/panzerknacker.mp3, .ogg ou .wav na área local do script. Se não encontrar um arquivo, tenta um ID numérico autorizado em ShiKopoMusicId no ambiente compartilhado. A leitura local depende de isfile, getcustomasset e suporte ao formato. Use somente áudio que tenha permissão para usar.

A solicitação de reprodução antecede a interface. O início audível depende da disponibilidade e decodificação da faixa. Se faltar o arquivo, o cartão permite tentar novamente sem reiniciar o HUD.

### Cache de áudio do Windows

[Sync-Music.ps1](tools/Sync-Music.ps1) guarda uma cópia por usuário em %LOCALAPPDATA%\ShiKopo\Audio\panzerknacker.mp3. Cada aplicativo lê uma cópia na sua própria pasta de trabalho. A sincronização é local e manual. O player não acessa o cache diretamente, e o áudio não acompanha o repositório.

Na raiz do projeto, execute no PowerShell quando instalar outro aplicativo ou ao trocar de PC. Sem parâmetros, o sincronizador procura as pastas de trabalho existentes do Xeno e do Real em %LOCALAPPDATA%. Se o cache estiver vazio, ele procura o MP3 nessas pastas, primeiro no Xeno.

    .\tools\Sync-Music.ps1

Para iniciar um PC novo com um MP3 local ou incluir outra pasta de trabalho já existente, use o comando correspondente com o caminho desejado.

    .\tools\Sync-Music.ps1 -SourceFile 'D:\Musica\panzerknacker.mp3'
    .\tools\Sync-Music.ps1 -Workspace 'D:\Aplicativo\workspace'

O sincronizador verifica SHA-256, ignora arquivos iguais e recusa substituir arquivos diferentes por padrão. A opção -ReplaceExisting preserva uma cópia .bak antes da troca. Uma pasta indicada com -Workspace substitui a busca automática nessa execução.

## Usar a versão corrigida

1. Use **ShiKopo.lua da branch main de [Zyntra074/ShiKopo](https://github.com/Zyntra074/ShiKopo/blob/main/ShiKopo.lua)**. Este é o repositório oficial deste trabalho; comandos antigos que apontam para outros repositórios podem carregar outra versão.
2. Se a versão antiga já está ativa, reconecte ao jogo antes do primeiro teste. Não é possível desfazer de fora as tarefas que a versão antiga não registrou.
3. Execute o conteúdo do arquivo local no ambiente de execução compatível que você já utiliza.
4. Em **Configs → Desempenho**, selecione **Econômico** se a prioridade for reduzir o custo dos recursos visuais.
5. Ao terminar, use **Descarregar HUB**. A versão corrigida também limpa seus recursos se sua interface principal for removida.

**Right Shift** abre/fecha o menu. **P**, por padrão, solta o cursor. Não há atalho Ctrl+R para respawn nesta versão.

Esta revisão não altera qualidade gráfica, resolução ou configurações do jogo. A otimização reduz o trabalho do próprio script.

## Perfis de desempenho

| Perfil | ESP | High Alert | Minimapa | Verificação da hitbox | Limite de estruturas do mapa |
|---|---:|---:|---:|---:|---:|
| Econômico | 20/s | 10/s | 10/s | aproximadamente 6,7/s | 150 |
| Equilibrado, padrão | 30/s | 20/s | 20/s | 10/s | 300 |
| Alta atualização | 60/s | 30/s | 30/s | 20/s | 600 |

São limites de atualização, não garantias de FPS. A câmera do Aimbot e o Shift Lock continuam acompanhando os quadros do cliente enquanto habilitados. Aquisição/validação de alvo usa intervalo próprio de aproximadamente 100 ms, e consultas de visibilidade repetidas têm cache curto.

- Recursos desligados não mantêm seus jobs de atualização por quadro.
- Neve decorativa começa desligada; pode ser ativada em Configs.
- Inventário do ESP só aloca desenhos quando solicitado e próximo da câmera.
- A lista de inventário é consultada a cada 0,5 s, enquanto sua posição visual acompanha a atualização do ESP.
- O minimapa usa consulta espacial limitada e cache. Cenários muito densos podem aparecer simplificados conforme o orçamento do perfil.
- Intervalos de clique pequenos estão sujeitos aos quadros do cliente e à duração do pulso. Não há promessa de 1.000 cliques/s.

O botão **Medir custo das funções** habilita a medição de custo dos jobs. **Mostrar diagnóstico** imprime contadores e erros no console do ambiente de execução. O campo ProfiledCalls separa as chamadas medidas das chamadas totais; a instrumentação começa desligada.

## Funcionalidades

- Respawn na posição de morte, com cancelamento por personagem e estado.
- Aimbot de câmera/cursor com FOV, suavização, partes aleatórias e filtros.
- Expansão de partes R6/R15 com restauração das propriedades.
- AutoShot e Auto Click com atalhos de teclado ou mouse e liberação de entrada ao desligar.
- ESP de caixas, nomes, vida, linhas e inventário.
- High Alert com bordas e setas.
- Minimapa de jogadores, elevação e estruturas.
- TP para jogador, TP por clique e destaque de jogadores para seleção.
- Anti-AFK, Shift Lock livre, favoritos e configurações.

“KillAuraCore” é o nome interno do recurso **Tp player**. Ele segue o alvo por teleporte e modifica colisões; não implementa ataque melee nesse bloco.

Sem a API Drawing, o restante da interface inicializa. Os controles de ESP/High Alert informam indisponibilidade e revertem o switch quando ativados.

## Configurações e favoritos

O salvamento é manual pelos botões de Configs:

- ShiKopo/Config.json: esquema 2, com valores e atalhos.
- ShiKopo/Config.json.bak: cópia anterior quando disponível e decodificável.
- ShiKopo/Config.json.tmp: etapa de escrita, removida após sucesso se o executor oferece exclusão.
- ShiKopo/Favorites.json: favoritos e sua ordem.

Esses caminhos são relativos ao espaço de arquivos do executor, não necessariamente à pasta Downloads.

São persistidos 54 controles, incluindo listas de exceção, partes de hitbox, alvo do Auto Click, alvo/time do TP, tamanho de nomes e perfil de desempenho. Atalhos são armazenados separadamente no mesmo esquema.

O carregamento aceita JSON legado e Base64 legado. Valores são validados antes da aplicação; recursos são desativados durante a mudança e reativados depois. Em falha de aplicação, o gerenciador tenta restaurar o estado anterior e informa erro. Em JSON principal ilegível, tenta o backup. Não há garantia de escrita atômica em APIs de executor.

## Reconectar e reexecutar

Reconectar continua disponível. A reexecução automática está desligada por padrão e **não baixa mais código de um branch remoto mutável**.

Para utilizá-la, o executor precisa oferecer fila após teleporte e leitura de arquivos. Salve uma cópia atualizada de ShiKopo.lua no caminho **ShiKopo/ShiKopo.lua dentro do espaço de arquivos do executor**. A opção agenda o conteúdo dessa cópia local. Se ela ou as APIs não estiverem disponíveis, a interface informa o motivo.

Alterar o arquivo em Downloads não atualiza automaticamente a cópia do espaço do executor.

## Fluxo de manutenção

Por solicitação do proprietário em 25/10/2026, o GitHub é a fonte oficial do script. Cada alteração concluída deve ser validada e publicada neste repositório junto com testes e documentação pertinentes. As cópias locais são temporárias para preparação e testes. Consulte [AGENTS.md](AGENTS.md).

A suíte está em [tests/](tests/). A validação de 2.1.2 está em [reports/2026-10-25-shikopo-lua/](reports/2026-10-25-shikopo-lua/); a troca da marca foi validada em [reports/2026-10-25-shikopo/](reports/2026-10-25-shikopo/); a entrega anterior permanece como evidência histórica em [reports/2026-10-25/](reports/2026-10-25/).

## Mapa do repositório

| Caminho | Conteúdo |
|---|---|
| [ShiKopo.lua](ShiKopo.lua) | Distribuição pronta para uso |
| [src/runtime](src/runtime/) | Ciclo de vida, inicialização e registro dos módulos |
| [src/modules](src/modules/) | 12 componentes em combat, player, shared e visual |
| [src/ui](src/ui/) | Janela, favoritos, controles, persistência e cinco abas |
| [tests](tests/) | Suítes Python, simuladores em mocks/ e cenários em integration/ |
| [docs](docs/) | [Arquitetura](docs/PROJECT.md), [testes](docs/TEST_INFRA.md) e [histórico de correções](docs/CORRECOES_E_DESEMPENHO.md) |
| [reports](reports/) | Resultados históricos por versão |
| [prototypes](prototypes/) | Estudos de interface independentes da distribuição |

## Editar e montar

Edite os fragmentos em [src](src/). Cada arquivo `.luau.inc` participa do mesmo programa Luau. A ordem em [manifest.txt](src/manifest.txt) preserva variáveis locais e funções que atravessam arquivos. Para adicionar um fragmento, registre o caminho uma vez no manifesto.

~~~powershell
python tools/build.py
python tools/build.py --check
~~~

O primeiro comando atualiza a distribuição. O segundo confere os bytes sem gravar. Versione os fontes e a distribuição juntos. O [histórico de alterações](CHANGELOG.md) registra as mudanças de estrutura.

## Executar testes de desenvolvimento

Ambiente validado: Python 3.12, Lupa 2.8 e Luau 0.744. O script Roblox não precisa de Python; estas ferramentas servem apenas aos testes.

No Windows, com Python disponível:

~~~powershell
python -m pip install -r requirements-dev.txt
python tests/setup_luau.py
python tests/run_all.py
~~~

O instalador baixa o pacote oficial do Luau, confere o SHA-256 fixado e o coloca em .tools/luau. Não instala executores Roblox. Também é possível definir LUAU_BIN e LUAU_COMPILER para ferramentas já disponíveis.

A validação inclui 150 casos funcionais e de sintaxe, dois testes de montagem, compilação de cinco arquivos Lua e a suíte de interface. Para repetir somente os testes do HUD, execute `python tests/test_hub.py --ui`.

O simulador permite testar inicialização, cancelamentos, alternâncias, configurações e contadores. Não reproduz física, permissões, rede ou FPS de um cliente real.

## Comparação de trabalho

Em simulação determinística de 10 s a 60 quadros/s:

| Cenário | Antes | Depois |
|---|---:|---:|
| Ocioso: callbacks dos serviços de quadro | 5.400 | 0 |
| Ocioso: desenhos ativos | 25 | 0 |
| ESP de 20 jogadores, sem inventário: desenhos totais | 485 | 100 |
| Mapa vazio com terreno ligado: enumerações completas | 601 | 0 |
| Mapa vazio: consultas espaciais limitadas | 0 | 10 |

A queda de trabalho está demonstrada nesses cenários. **O ganho de FPS no Roblox não foi medido** e varia conforme jogo, executor, dispositivo e recursos ativos.

As escolhas seguem a orientação de reservar o render step para trabalho necessário a cada quadro: [Roblox Task Scheduler](https://create.roblox.com/docs/performance-optimization/microprofiler/task-scheduler). O mapa usa a consulta documentada em [WorldRoot:GetPartBoundsInRadius](https://create.roblox.com/docs/reference/engine/classes/WorldRoot#GetPartBoundsInRadius).

## Origem e licença

A cópia recebida menciona DreeZy como autor e dois repositórios diferentes. A relação entre eles não foi confirmada. O proprietário autorizou a publicação desta revisão em `Zyntra074/ShiKopo`; isso não confirma a autoria ou licença do código original.

A distribuição recebida não possui texto completo de licença. Não foi criada uma licença em nome do autor. Os avisos originais sobre detecção e consequências do uso de scripts continuam relevantes; não há garantia de indetectabilidade ou compatibilidade com todos os executores.

