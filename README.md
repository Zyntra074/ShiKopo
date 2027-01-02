# ShiKopo 2.28.3

## Créditos

**Configs → Informações** mostra a foto, o nome e o @ do único autor no Discord, [Libra](https://discord.com/users/1399195457326026792). A consulta pública à JAPI usa o ID do autor e dispensa token. O cliente consulta ao abrir a aba e a cada cinco minutos enquanto visível, com intervalo mínimo de um minuto após falhas. A JAPI pode entregar dados em cache. O nome inicial e o identificador vêm da consulta feita na versão 2.27.0.

A foto em PNG vem do CDN do Discord. O script guarda uma imagem por versão da foto na pasta ShiKopo. É necessário acesso HTTP e suporte a `writefile` e `getcustomasset` ou `getsynasset` para exibir o arquivo local. Sem esse suporte, o cartão mostra a inicial. O perfil fica disponível no último estado válido da sessão se a consulta falhar.

## Minimapa

Em **Visual → Minimapa (Radar)**, ligue o minimapa e ative **Mostrar Mapa (Terreno)** para incluir estruturas. Os pontos dos outros jogadores têm 5 px. Fora da espectação, o topo acompanha a câmera nos dois modos. Por padrão, a seta branca de 11 × 13 px indica a direção do corpo em relação à câmera. Clique na mira em **Formato**, à esquerda do círculo e do quadrado, para manter o ponteiro para cima. Com a mira ativa, girar o corpo sem mover a câmera mantém o cenário e a seta parados. A opção é salva em `minimapHeadingUp`. A coluna ao lado do ponto de cada jogador aponta para cima ou para baixo e troca de lado perto da borda.

| Diferença de altura em studs | Indicação |
| --- | --- |
| Menos de 6 | Só o ponto |
| 6 a menos de 14 | Uma seta |
| 14 a menos de 28 | Duas setas |
| 28 ou mais | Três setas |

**Zoom** define o alcance do centro à borda em studs. **Render** limita a distância das estruturas. Aumentá-lo além da área visível não amplia o mapa. No formato quadrado, os jogadores também aparecem nos cantos. O padrão continua com 150 px de diâmetro, zoom de 250 studs e render de 500 studs.

Ao usar o olho em **Jogadores**, o ponto da pessoa observada fica no centro. O terreno e os desníveis acompanham essa pessoa. Sua seta aparece na sua posição dentro do alcance. Durante a espectação, o mapa mantém a orientação fixa. Girar a câmera não desloca nem gira sua seta. A posição indica a distância e a direção em relação ao observado, e a ponta acompanha o seu corpo. Ao encerrar a espectação, a mira volta a funcionar conforme a preferência salva.

Com o cursor sobre o minimapa, role a roda para frente para aproximar ou para trás para ver mais terreno. Cada passo ajusta o alcance em 10 studs, de 50 a 500. Arraste uma borda para ajustar o tamanho entre 100 e 300 px. Arraste pelo interior para mover. **Travar (Não Arrastar)** fixa posição e tamanho e mantém o zoom disponível. Os dois ajustes atualizam os controles do painel e acompanham a configuração salva.

As marcações em **Jogadores** têm prioridade sobre a cor do time. Aliados aparecem em azul e inimigos em vermelho. Só o ponto muda de cor. As setas de altura ficam brancas.

O piso inferior aparece mais escuro. Plataformas elevadas, rampas e paredes ganham tons progressivamente mais claros. Só entram peças consultáveis no cliente. MeshParts, uniões e rampas usam aproximações orientadas. O minimapa não reconstrói os voxels de Terrain. Veja [arquitetura e medições](docs/MINIMAPA.md).

## Noclip

Em **User → Voo**, use **Noclip** ou pressione **N**. O atalho é configurável e o controle começa desligado (`noclipEnabled`). O Fly continua independente em **J**. O Noclip desativa também a colisão com o chão. Para manter a altura, ative o Fly antes.

Ao desligar, o hub restaura as colisões originais, exceto nas partes ainda usadas pelo TP de jogador. O Noclip acompanha o respawn. Os testes usam o simulador local. O comportamento no Roblox e a correção de posição pelo servidor ainda não foram verificados.

## Interface para desktop

O ShiKopo usa teclado e mouse. As cinco abas ficam abaixo do cabeçalho. O painel vertical abre à direita com duas colunas e rolagem compartilhada. Arraste o cabeçalho para reposicioná-lo. Na aba User, clique no olho de TP para abrir Destino com Alvo, Equipe e Posição do TP. O arquivo de distribuição continua sendo [ShiKopo.lua](ShiKopo.lua).

- **Abertura automática** mostra a aba em organização, a quantidade acumulada de botões e campos nas páginas e o progresso das etapas. O painel abre sozinho.
- **Seleção múltipla** permite marcar e desmarcar nomes diretamente. Os selecionados ficam em rosa no topo. Clique novamente no campo para recolher a lista.
- **Configs → Desempenho → Interface simples de desempenho** mostra o contador por padrão. Desmarque para ocultá-lo.
- **Desbloquear FPS** começa desligado. Na abertura, o Hub preserva limites positivos até 240 FPS. Para um limite herdado acima disso, zero ou leitura inválida, solicita 240 FPS quando as funções de controle estão disponíveis. Requer leitura e escrita do limite no ambiente atual. O Hub solicita a remoção do limite. Se o valor não mudar após meio segundo, tenta um teto de 480 FPS quando o anterior é menor. Durante três segundos, o Hub conta eventos de renderização pelo tempo transcorrido. Se a consulta do limite ficar indisponível após um pedido aceito, uma média superior a 240 FPS pode manter a opção ligada. A mensagem “240 FPS superados” indica a média da janela de três segundos. O contador do topo atualiza a cada 250 ms e pode mostrar outro valor. O console inclui o limite apenas quando a consulta retorna um número. Um limite maior não garante uma taxa maior. Desligar ou descarregar o Hub tenta restaurar o limite anterior. Use Salvar ajustes e Carregar ajustes para guardar e reaplicar as preferências.
- **User → Fling → Anti-Fling** vem desligado. Tenta reduzir impulsos bruscos no seu avatar, sem alterar colisões ou outros personagens. Fica suspenso durante o Fly do Hub e em assentos. Lançadores do mapa podem acionar a proteção.
- **User → Fling → Fling** fica logo abaixo de Anti-Fling e começa desligado. Com a opção ativa, o avatar continua normal e usa o pulso de velocidade do walkfling: no Heartbeat, o HumanoidRootPart (ou Torso/UpperTorso) recebe AssemblyLinearVelocity = velocidade × 50000 + (0, 50000, 0); no RenderStepped a velocidade anterior é restaurada e no Stepped é aplicado um acréscimo vertical alternado de +0,1 e −0,1 studs/s. O contato durante o pulso arremessa outros jogadores. O Fling não usa noclip, densidade infinita, Massless nem BodyAngularVelocity e não altera outras partes. Ao desligar, morrer, trocar de personagem ou encerrar o Hub, a velocidade base é restaurada e os jobs são encerrados. O mecanismo segue walkflings públicos da comunidade (o Infinite Yield oficial não tem walkfling). O contato com outro jogador depende da física e da posse de rede do cliente, sem script de servidor; o efeito no Roblox real não foi verificado. Anti-Fling e Fling funcionam de forma independente.
- **Visual → ESP Jogadores → ESP → Cor do time** usa a cor definida pela experiência para a caixa, o nome e as linhas. A opção começa desligada. Ao ativá-la, as amostras exibem × e o RGB fica pausado. Passe o mouse sobre a opção ou uma amostra para ver o motivo. Desative para recuperar a paleta anterior. Jogadores neutros ou sem time válido aparecem em branco.
- O **barquinho de papel** no canto direito do cabeçalho de **Visual → ESP Jogadores** liga e desliga o Outline. Ele abre uma prévia 3D do seu avatar, mesmo com o ESP desligado. Fechar pelo Menu ou minimizar o painel oculta a prévia sem desmarcar Outline. Ela volta ao reabrir o painel se a opção continuar ativa. Com **ESP** ativo, a prévia acompanha as opções de Box, nomes, vida, linhas e inventário. Sem opções ativas, nenhuma marcação aparece. Os nomes usam tamanho 12. Clique na amostra de Box, nomes ou linhas para escolher uma cor ou digitar seis dígitos hexadecimais com ou sem #. Confirme com Enter ou saindo do campo. O botão **RGB** alterna as cores em ciclos de seis segundos e bloqueia a edição manual até ser desligado. A última cor fixa fica salva por componente. O inventário só aparece quando há ferramentas equipadas ou na mochila. O avatar fica em pose de repouso mesmo quando você abre o Outline durante uma caminhada. A câmera gira em sentido horário. Arraste com o botão esquerdo sobre o modelo para girar e inclinar. Após quatro segundos sem movimento manual, a câmera volta à altura central e o giro é retomado. Arraste pelo cabeçalho ou pelas bordas para mover a janela. Para trocar de lado, leve o cursor além da borda oposta do painel que bloqueia a passagem. A prévia diminui ou se oculta quando falta espaço e volta automaticamente. A cópia é atualizada ao renascer ou trocar acessórios.
- **FPS e ping** aparecem no topo mesmo com o menu minimizado. Arraste com o botão esquerdo para mover apenas na horizontal. O contador para a 8 px da barra e salta quando o cursor cruza a borda oposta. O contador mostra a média de FPS em intervalos de aproximadamente 250 ms e a latência de rede em milissegundos. Um traço indica leitura indisponível.
- **Jogadores** abre uma galeria com seis retratos por linha. Ela ocupa cerca de 380 × 250 px e chega a 551 × 250 px com o Outline. Em telas menores, a janela se ajusta ao espaço disponível. Busque pelo nome ou @ e clique na foto. A ficha inferior exibe retrato, nome, @, classificação pessoal e o nome e a cor da equipe. Sem equipe, mostra **Sem time**. O painel 3D à direita acompanha a janela. Arraste pelo título para mover o conjunto ou pelo modelo para ajustar o ângulo. A câmera da prévia gira a 18°/s ao redor da pose de repouso, independentemente do Outline local. O olho inicia ou encerra a câmera de espectador, o escudo marca um aliado e as espadas marcam um inimigo. Durante a espectação, Aimbot e Aim Assist ficam pausados e o círculo de mira fica oculto, inclusive enquanto o personagem renasce. Ao sair, pressione novamente o atalho para usar a mira. Fechar a janela ou trocar de jogador encerra a observação. Cada modo de Aim ignora aliados (ponto azul) e prioriza inimigos (ponto vermelho) sobre neutros dentro do raio. Os filtros de equipe, amigos e visibilidade continuam valendo. Os pontos aparecem no torso e só ficam visíveis através de paredes com o ESP ligado. As marcações duram até a saída do jogador. Clique novamente na mesma marcação para removê-la.
- **Barra superior** mostra Menu, Favoritos, Buscar e Jogadores. Passe o mouse sobre um deles para ver o nome. A altura permanece estável ao abrir listas, filtrar ou trocar de aba.
- **Configs → Aparência → Tema** aplica Iris (violeta), Jade (verde) ou Rosa na hora. Salve a configuração para guardar a escolha. Perfis antigos continuam válidos.
- **Buscar no Hub** pesquisa nas cinco páginas. Digite “renascer” para encontrar uma opção, “Gerenciamento” para ver a categoria inteira ou “visual radar” para combinar página e nome. Os resultados mostram a página de origem e permitem usar os controles diretamente.
- **Menu** e **Minimizar** deixam a barra disponível ao ocultar a janela. Clique em **Menu** para restaurar o painel. Favoritos pode permanecer aberto.
- **Buscar** abre o campo no cabeçalho e oculta a navegação. O **×** ao lado da busca volta à página anterior. A busca aceita variações de acento, espaço e hífen. Quando uma palavra de 5 a 32 caracteres não retorna nada, a busca tenta corrigir um erro de digitação.
- **Janelas** podem ser arrastadas pelo cabeçalho. As janelas flutuantes ficam acima do menu. Clique na parte visível de uma delas para trazê-la à frente.
- **Três pontos** abrem os ajustes de cada controle. Uma caixa preenchida com o centro escuro indica uma opção ativa.
- **Favoritos** abre o painel de acesso rápido pela barra superior. Clique com o botão direito no nome de um interruptor e use a estrela. O fundo escuro indica a área de clique. O contador mostra os itens disponíveis. Arraste pelo nome para reordenar.
- **Listas** destacam a seleção ao abrir.
- **Barras** permitem arrastar ou clicar entre os dígitos e editar sem selecionar o número inteiro. Enter ou um clique fora confirma. Esc cancela. O valor fica entre o mínimo e o máximo de cada barra. No voo, edite a velocidade normal. No ombro, use vírgula ou ponto para os décimos.
- **Listas** ficam no olho de TP, Aim, Hitbox e AutoShot. Clique de novo para recolher ou escolha outro olho. Tema e perfil continuam em Configs.
- **Atalhos** podem ser editados com o botão esquerdo ou removidos com o direito sobre o campo. O traço indica que a ação está sem tecla. Durante a edição, pressione uma tecla ou clique com o botão esquerdo na metade M1 ou M2 do mouse desenhado na aba lateral. Esc e Backspace também removem durante a edição, mas podem abrir o menu do Roblox ou soltar um item. Salve os ajustes para manter a escolha. Trocar de aba ou perder o foco cancela a edição.

Consulte o [estudo visual](docs/PESQUISA_HUD.md) e os [resultados dos testes](reports/2.28.3-jogadores/). O [protótipo HTML](prototypes/README.md) preserva os estudos anteriores.

## Arquivo principal

O arquivo principal agora é **[ShiKopo.lua](ShiKopo.lua)**, anteriormente chamado RespawnHUD.lua. Atualize referências e links que ainda apontem para o nome anterior. Para reabrir após teleporte, consulte a seção Reconectar.

## Nome e arquivos anteriores

O hub agora se chama **ShiKopo**, incluindo menu, notificações e diagnóstico. As novas configurações e favoritos ficam em `ShiKopo/`. Quando há arquivos em `DreeZyHub/` e o destino ainda não existe, a inicialização copia `Config.json`, `Config.json.bak` e `Favorites.json` sem remover os originais. Os arquivos novos têm prioridade; a restauração automática depende da opção em Gerenciamento. Falhas na importação são registradas no diagnóstico.

O Hub não baixa scripts nem substitui arquivos locais durante a reconexão.

## Som de abertura

A vinheta usa o trecho de 13 a 19 segundos da faixa Roblox 126967842691483. O volume do Sound sobe de 10% a 30% em 1,5 s e começa a diminuir quando o painel aparece. A saída final começa aos 16,5 s da faixa. A vinheta respeita o volume geral do Roblox. Se o Hub detectar volume zero na inicialização, pula a vinheta. Aumentar o volume não inicia uma nova reprodução. Se a faixa não estiver pronta em 1,5 s, a abertura segue sem som.

## Usar a versão corrigida

1. Use **ShiKopo.lua da branch main de [Zyntra074/ShiKopo](https://github.com/Zyntra074/ShiKopo/blob/main/ShiKopo.lua)**. Este é o repositório oficial deste trabalho; comandos antigos que apontam para outros repositórios podem carregar outra versão.
2. Se a versão antiga já está ativa, reconecte ao jogo antes do primeiro teste. Não é possível desfazer de fora as tarefas que a versão antiga não registrou.
3. Execute o conteúdo do arquivo local no ambiente de execução compatível que você já utiliza.
4. Em **Configs → Desempenho**, selecione **Econômico** se a prioridade for reduzir o custo dos recursos visuais.
5. Ao terminar, use **Descarregar HUB**. A versão corrigida também limpa seus recursos se sua interface principal for removida.

**P**, por padrão, solta o cursor. Não há atalho Ctrl+R para respawn nesta versão.

Esta revisão não altera qualidade gráfica, resolução ou configurações do jogo. A otimização reduz o trabalho do próprio script.

## Voo

Em **User → Voo**, clique em Fly ou pressione **J** para ligar e desligar. Clique no atalho para trocá-lo. Segure W e mire para cima ou para baixo para subir ou mergulhar. S recua e A/D movem o personagem para os lados. Espaço e Ctrl não controlam o voo. Segure qualquer Shift para dobrar a velocidade. Ao soltar WASD, o personagem paira e continua virado para onde você olha.

Os três pontos mostram a velocidade normal e a acelerada em studs/s. O controle começa em 65/130. Cada quarto da barra à direita dobra a velocidade, até 260/520. Salve os ajustes para conservar a escolha. O voo fica suspenso enquanto o personagem está sentado e volta após o respawn se continuar ligado.

## Perfis de desempenho

| Perfil | ESP | Minimapa | Verificação da hitbox | Limite de estruturas do mapa |
|---|---:|---:|---:|---:|
| Econômico | 20/s | 10/s | aproximadamente 6,7/s | 150 |
| Equilibrado, padrão | 30/s | 20/s | 10/s | 300 |
| Alta atualização | 60/s | 30/s | 20/s | 600 |

São limites de atualização, não garantias de FPS. A câmera do Aimbot e o Shift Lock continuam acompanhando os quadros do cliente enquanto habilitados. A aquisição e a verificação de visibilidade ocorrem em intervalos de aproximadamente 100 ms. A cada quadro ativo, o Aimbot confere vida, filtros, vínculo da parte com o personagem atual e FOV antes de mover a câmera. Após perder o alvo, aguarda a próxima busca.

- Recursos desligados não mantêm seus jobs de atualização por quadro.
- Neve decorativa começa desligada; pode ser ativada em Configs.
- Inventário do ESP só aloca desenhos quando solicitado e próximo da câmera.
- A lista de inventário é consultada a cada 0,5 s, enquanto sua posição visual acompanha a atualização do ESP.
- O minimapa usa consulta espacial limitada e cache. Cenários muito densos podem aparecer simplificados conforme o orçamento do perfil.
- Intervalos de clique pequenos estão sujeitos aos quadros do cliente e à duração do pulso. Não há promessa de 1.000 cliques/s.

O botão **Medir custo das funções** habilita a medição de custo dos jobs. **Mostrar diagnóstico** imprime contadores e erros no console do ambiente de execução. O campo ProfiledCalls separa as chamadas medidas das chamadas totais; a instrumentação começa desligada.

## Funcionalidades

- Respawn na posição de morte, com cancelamento por personagem e estado.
- **Combate → Aim** mantém Aimbot e Aim Assist com atalhos independentes (M2 por padrão). Ativar um desliga o outro. Suavização e FOV continuam no painel principal. O bonequinho abre uma aba de 184 px com seis regiões (Cabeça, Torso, braços e pernas) que definem onde o Aimbot pode mirar. Com Random Parts desligado, o Aimbot escolhe a parte visível mais próxima do centro da mira entre as regiões marcadas; sem regiões marcadas ou sem parte visível no FOV, não adquire alvo. Com Random Parts ligado, cada região marcada com parte visível no FOV tem a mesma chance, independentemente das subpartes R6/R15 (3 regiões = 33,33% cada; 4 = 25%; 5 = 20%; 6 = 16,67%), e a parte é trocada a cada 0,15–0,4 s. Trocar Random Parts durante o uso descarta a parte atual e reaplica a regra. A aba mostra a quantidade marcada ou, com Random Parts ligado, a porcentagem por região; a seleção é salva em `aimbotBodyParts` e uma seleção vazia também é preservada. Random Parts fica abaixo da figura. A suavização vai de 1 a 20 e começa em 3. Valores maiores tornam a resposta mais gradual. As exceções do ícone de olho e as marcações da lista continuam compartilhadas.
- Expansão de partes R6/R15 com restauração das propriedades.
- AutoShot e Auto Click com atalhos de teclado ou mouse e liberação de entrada ao desligar.
- ESP de caixas, nomes, vida, linhas e inventário.
- Minimapa de jogadores, elevação e estruturas.
- TP para jogador, TP por clique e destaque de jogadores para seleção.
- Anti-AFK, Shift Lock livre, Fling walkfling, favoritos e configurações.

“KillAuraCore” é o nome interno do recurso **Tp player**. Ele segue o alvo por teleporte e modifica colisões; não implementa ataque melee nesse bloco.

Sem a API Drawing, o restante da interface inicializa. Os controles de ESP informam indisponibilidade e revertem o switch quando ativados.

## Configurações e favoritos

Em **Configs → Gerenciamento**, escolha como guardar os ajustes.

- **Salvar automaticamente** começa desligado. Ao ligar, grava a sessão atual e a restaura na próxima execução. A cada dois segundos o Hub verifica mudanças e só grava se necessário. Também tenta salvar antes de reconectar e ao fechar normalmente. Uma interrupção abrupta pode perder as mudanças mais recentes.
- **Saves** abre o gerenciador de perfis. Digite um nome de até 40 caracteres e clique em **Salvar**. Para atualizar um perfil existente, confirme em **Substituir**. Para restaurar, escolha o nome na lista e clique em **Carregar**. Para remover o perfil, clique em **Excluir** e depois em **Confirmar exclusão** em até seis segundos. Trocar a seleção, editar o nome ou fechar Saves cancela a confirmação. A lista atualiza imediatamente após a exclusão, sem precisar reabrir o painel. A exclusão remove também o backup e o temporário desse perfil. Os ajustes em uso continuam ativos. Sem `listfiles`, digite o nome diretamente. Não há limite de quantidade definido pelo Hub. O espaço e as permissões de arquivos do executor determinam a capacidade.
- **Salvar ajustes** e **Carregar ajustes** mantêm o arquivo rápido das versões anteriores.

A opção automática é independente dos perfis. Carregar um perfil com a opção ligada atualiza a sessão automática no próximo ciclo. Alterar a sessão depois não altera o perfil manual.

Os arquivos ficam na pasta `ShiKopo/` do executor. A sessão usa `Automatic.json`, a preferência usa `Automatic.txt`, cada perfil usa `Perfil-<nome>.json` e os ajustes rápidos usam `Config.json`. A gravação usa um temporário `.tmp` e conserva a versão válida anterior em `.bak`. Se a sessão automática e o backup falharem ao abrir, o Hub pausa o salvamento para preservar os arquivos.

Os saves incluem controles, atalhos, tema, cores, opções de desempenho, favoritos e sua ordem, dimensões do HUD de favoritos, posição do indicador de desempenho e posições do menu, da galeria e do minimapa. A posição do minimapa fica em pixels e é limitada ao espaço disponível. Favoritos também continuam em `Favorites.json`.

Jogadores, equipes específicas, marcações, alvo observado e exceções individuais pertencem à partida. Carregar não substitui as seleções atuais por nomes de outra partida. A opção geral **Amigos**, a tecla do Auto Click e as partes do corpo selecionadas continuam salvas.

O carregamento aceita JSON legado e Base64 legado. Valores são validados antes da aplicação; recursos são desativados durante a mudança e reativados depois. Em falha de aplicação, o gerenciador tenta restaurar o estado anterior e informa erro. Se o principal estiver ilegível ou contiver valores inválidos, o Hub tenta o backup e informa a recuperação. Uma versão desconhecida do arquivo principal bloqueia o carregamento e a gravação. Favoritos inválidos abrem como lista vazia e o arquivo é preservado até a próxima edição. Não há garantia de escrita atômica em APIs de executor.

## Reconectar

Em **Configs → Servidores**, ative **Autoexecutar script** e clique em **Reconectar**. A opção acompanha a viagem e permanece ligada na chegada. Se Salvar automaticamente estiver ligado, a próxima execução também restaura a sessão.

Na execução por arquivo, mantenha a mesma versão do Hub em `ShiKopo/ShiKopo.lua` ou `ShiKopo.lua` na raiz de arquivos do ambiente. O primeiro caminho tem prioridade. É necessário suporte à fila de teleporte, à leitura local e à execução de Luau no destino. O marcador de versão verifica compatibilidade e não autentica o arquivo. Use apenas sua cópia de confiança.

A reabertura depende dos dados da viagem iniciada pelo botão e do mesmo PlaceId. Não se aplica a abrir o Roblox do zero, sair pelo menu ou entrar em outra experiência. Se faltar a cópia compatível ou o agendamento falhar, o Hub informa o motivo e permite reconectar sem reabrir.

## Fluxo de manutenção

Por solicitação do proprietário em 25/10/2026, o GitHub é a fonte oficial do script. Cada alteração concluída deve ser validada e publicada neste repositório junto com testes e documentação pertinentes. As cópias locais são temporárias para preparação e testes. Consulte [AGENTS.md](AGENTS.md).

A suíte está em [tests/](tests/). A validação de 2.1.2 está em [reports/2026-10-25-shikopo-lua/](reports/2026-10-25-shikopo-lua/); a troca da marca foi validada em [reports/2026-10-25-shikopo/](reports/2026-10-25-shikopo/); a entrega anterior permanece como evidência histórica em [reports/2026-10-25/](reports/2026-10-25/).

## Mapa do repositório

| Caminho | Conteúdo |
|---|---|
| [ShiKopo.lua](ShiKopo.lua) | Distribuição pronta para uso |
| [src/runtime](src/runtime/) | Ciclo de vida, inicialização e registro dos módulos |
| [src/modules](src/modules/) | 13 componentes em combat, player, shared e visual |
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

A validação inclui 203 casos funcionais e de sintaxe, dois testes de montagem, compilação de cinco arquivos Lua/Luau e a suíte de interface. Para repetir somente os testes do HUD, execute `python tests/test_hub.py --ui`.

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

