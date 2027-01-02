# Changelog

## 2.28.3

- Espectar pausa Aimbot e Aim Assist e oculta o círculo de mira. Ao sair, um novo comando é necessário para retomar a mira.
- A ficha de Jogadores mostra a equipe atual e sua cor ao lado da classificação pessoal.
- [Resultados dos testes](reports/2.28.3-jogadores/).

## 2.28.2

- Saves remove a linha do perfil excluído imediatamente e mantém a rolagem dentro da lista restante. Uma listagem desatualizada do executor não faz o nome reaparecer.
- [Resultados dos testes](reports/2.28.2-saves/).

## 2.28.1

- Em Configs → Gerenciamento → Saves, Excluir pede confirmação e remove apenas o perfil escolhido, seu backup e seu arquivo temporário. A confirmação expira em seis segundos.
- [Resultados dos testes](reports/2.28.1-saves/).

## 2.28.0

- Gerenciamento ganhou salvamento automático opcional e perfis com nome. Os botões de ajustes rápidos continuam disponíveis.
- Posições, favoritos, preferências e atalhos acompanham os saves. Jogadores e equipes específicos ficam na sessão.
- A lista de perfis reutiliza cinco linhas. O Hub confirma substituições e mantém um backup por arquivo.
- [Testes dos saves](reports/2.28.0-saves/).

## 2.27.2

- Durante a espectação, girar a câmera deixa de deslocar a seta local. O mapa mantém a orientação fixa e o jogador observado continua no centro.
- [Relatórios de teste](reports/2.27.2-minimapa/).

## 2.27.1

- O minimapa centraliza o jogador observado pela galeria. Terreno, marcadores e diferenças de altura acompanham o novo centro.
- Durante a espectação, a seta local gira apenas com o próprio corpo. Ao sair, o mapa volta à preferência de centralização anterior.
- [Testes do minimapa](reports/2.27.1-minimapa/).

## 2.27.0

- Removidos Alerta de ameaça, Mostrar nas bordas, setas direcionais e respectivos controles, rotinas e opções de desempenho. Configurações antigas continuam legíveis.
- Visual exibe ESP Jogadores à esquerda e Minimapa à direita.
- Configs → Informações ganhou um cartão de créditos com o perfil do autor no Discord. Ver versão continua disponível.
- [Relatórios de teste](reports/2.27.0-creditos/).

## 2.26.1

- A roda sobre o minimapa ajusta o alcance pelo evento de entrada do mouse mesmo quando a ação da câmera não é chamada. O zoom continua sincronizado com o painel.
- A galeria de Jogadores e o Outline anexado ficam 12% menores em largura e altura. A grade conserva seis colunas e a tipografia foi ajustada para a nova escala.
- [Relatórios do simulador](reports/2.26.1-visual/).

## 2.26.0

- A roda sobre o minimapa aproxima para frente e afasta para trás, com alcance de 50 a 500 studs.
- Arrastar o contorno ajusta o tamanho de 100 a 300 px. O interior move o mapa. A trava bloqueia os dois arrastes e mantém a roda ativa. Tamanho e zoom ficam sincronizados com o painel e a configuração salva.
- As marcações pessoais mudam a cor do ponto para azul ou vermelho. As setas de altura continuam brancas.
- [Resultados do simulador](reports/2.26.0-minimapa/).

## 2.25.2

- A seta local passa de 15 × 17 para 11 × 13 px. Os pontos dos outros jogadores continuam com 5 px.
- O cenário e os marcadores seguem a câmera também com a mira ligada. A seta fica para cima nesse modo. Com a mira desligada, só a seta mostra a direção relativa do corpo.
- A guia Visual usa um olho simétrico com bordas suavizadas. O barquinho fica na extremidade direita do cabeçalho, alinhado com o controle de ESP.
- [Resultados do simulador](reports/2.25.2-visual/).

## 2.25.1

- A guia Visual ganhou um olho com contorno contínuo. O botão de barquinho após ESP Jogadores substitui a linha Outline e mantém a chave avatarPreviewEnabled, a busca e os favoritos.
- Os pontos de outros jogadores passam de 6 para 5 px. Em Formato, a mira fixa o ponteiro local para cima e orienta o cenário pelo corpo. O modo é independente do formato e fica desligado por padrão.
- [Resultados do simulador e da interface](reports/2.25.1-visual/).

## 2.25.0

- O minimapa ganhou um ponteiro de direção e indicadores laterais de desnível com uma, duas ou três setas. O ponto de jogador mantém o tamanho nos três níveis.
- O recorte considera a extensão das paredes, a rotação da câmera, a forma do mapa e os andares próximos aos pés do avatar. Peças móveis passam a atualizar a posição. As totalmente invisíveis deixam de aparecer mesmo com colisão.
- A camada de estruturas gira em conjunto. A consulta espacial e a criação de elementos têm limites de trabalho. A configuração existente de tamanho, alcance, formato, terreno, arraste e perfis continua válida.
- [Relatórios do simulador](reports/2.25.0-minimapa/) e [método de comparação](docs/MINIMAPA.md).

## 2.24.0

- A janela Jogadores recebe a galeria de retratos com busca, ficha de perfil e ações por ícones. Ao selecionar alguém, a área de 432 × 284 px se expande para 626 × 284 px com o Outline à direita. As duas áreas compartilham arraste e escala.
- Os Outlines usam cópias independentes. Antes do enquadramento, cada cópia perde o Animator e volta à pose de repouso pela hierarquia de juntas e soldas. O giro e o ajuste manual continuam disponíveis nos dois visores.
- O simulador cobre troca de jogador durante uma atualização pendente, acessórios, respawn, saída e fechamento. A renderização de avatares no Roblox ainda requer validação no cliente.

## 2.23.0

- Novo Noclip em User → Voo, com tecla N configurável e estado salvo em noclipEnabled. A implementação segue a ideia de percorrer as partes locais no Stepped do [Infinite Yield](https://github.com/DarkNetworks/Infinite-Yield/blob/bd7d651997bad79add9428ee147eb88307524de8/latest.lua#L6719-L6739).
- O TP e o Noclip compartilham a restauração de CanCollide. A suíte cobre acessórios removidos, morte, respawn, encerramento e desligamento dos controles nas duas ordens.

## 2.22.0

- O Fling em User → Fling passa a usar o mecanismo walkfling: o avatar local continua normal, sem noclip, densidade infinita, Massless, giro nem BodyAngularVelocity. A referência é o walkfling usado em scripts públicos da comunidade (como 18drsl-bot/walkfling-gui) e o protótipo local fling-basico.lua; o repositório oficial do Infinite Yield não possui comando walkfling.
- Enquanto flingEnabled estiver ligado, o HumanoidRootPart (ou Torso/UpperTorso) recebe no Heartbeat AssemblyLinearVelocity = velocidade × 50000 + (0, 50000, 0). No RenderStepped a velocidade anterior é restaurada e no Stepped é aplicado um acréscimo vertical alternado de +0,1 e −0,1 studs/s. O pulso breve e o contato resultante arremessam outros jogadores.
- O Fling altera somente a velocidade do root local, sem tocar nas demais partes, acessórios, propriedades físicas, colisões ou BodyAngularVelocity existentes. Pulsos repetidos não acumulam e um root ancorado não recebe pulso. Ao desligar, morrer, trocar de personagem ou encerrar o runtime, a velocidade base é restaurada e os jobs Fling, FlingRestore e FlingFlip são removidos.
- A integração cobre o ciclo Heartbeat → RenderStepped → Stepped, ausência de alterações visuais ou físicas, pulsos repetidos sem acúmulo, partes novas e soltas, root ancorado, personagem ausente ou morto, retomada com vida, respawn e troca de personagem, fallback de Torso, Destroy do runtime, persistência e valor inválido. O Fling continua somente cliente, sem script de servidor nem RemoteEvent; a física e a replicação para outros jogadores no Roblox real não foram verificadas.

## 2.21.0

- O interruptor Fling em User → Fling e a chave flingEnabled continuam iguais, mas o mecanismo agora reproduz o fling do Infinite Yield (DarkNetworks/Infinite-Yield, latest.lua 5.9.3): todas as BaseParts do avatar local recebem CustomPhysicalProperties com densidade math.huge, atrito 0,3 e elasticidade 0,5; o noclip é reaplicado a cada passo; partes diretas ficam com CanCollide=false, Massless=true e velocidade linear zerada; após 0,1 s, um BodyAngularVelocity é criado no HumanoidRootPart (ou Torso/UpperTorso) com AngularVelocity (0, 99999, 0), MaxTorque (0, math.huge, 0) e P=math.huge.
- O giro alterna 0,2 s ligado e 0,1 s desligado, repetidamente, enquanto Fling estiver ativo. O job acompanha partes novas para o noclip.
- Diferente do original, o ShiKopo guarda e restaura os valores anteriores de CustomPhysicalProperties, CanCollide e Massless ao desligar, morrer, trocar de personagem ou encerrar o runtime. Apenas o BodyAngularVelocity criado pelo Fling (ShiKopoFlingSpin) é removido; outros BodyAngularVelocity do avatar são preservados.
- A integração cobre propriedades, agenda do giro, restauração, partes novas, morte/respawn, fallback de Torso, encerramento, persistência e valor inválido. O Fling continua somente cliente, sem script de servidor nem RemoteEvent; a física e a replicação para outros jogadores no Roblox real não foram verificadas.

## 2.20.0

- A categoria "Proteção" da aba User passou a se chamar "Fling" e mantém Anti-Fling. O novo interruptor Fling fica logo abaixo, começa desligado e é persistido em flingEnabled (66 controles).
- Com Fling ligado, o toque em outro jogador aplica um impulso no HumanoidRootPart dele: 450 studs/s na horizontal e 220 studs/s para cima, multiplicado pela AssemblyMass do alvo. A direção horizontal vai da posição do avatar local até o alvo e, quando os centros coincidem, usa o LookVector horizontal do avatar local. O alcance é de 16 studs na horizontal e na vertical, com espera de 1 s por alvo.
- O FlingCore é somente cliente e acompanha personagem, respawn e partes novas do avatar local. O impulso em outro personagem depende da posse de rede no jogo; não há script de servidor, RemoteEvent nem fila de replicação. O comportamento no Roblox real não foi verificado.
- A integração cobre impulso, direção, massa, alcance, espera, alvos inválidos, respawn, limpeza, persistência e a nova categoria na interface.

## 2.19.0

- As seis regiões do boneco em Combate → Aim agora definem onde o Aimbot pode mirar. A seleção começa com todas marcadas e é persistida em aimbotBodyParts (65 controles).
- Sem Random Parts, o Aimbot escolhe a parte visível mais próxima do centro da mira entre as regiões marcadas. Sem regiões marcadas ou sem parte visível no FOV, não adquire alvo.
- Com Random Parts, cada região marcada com parte visível no FOV tem a mesma chance, independentemente da quantidade de subpartes R6/R15 (3 regiões = 33,33% cada; 4 = 25%; 5 = 20%; 6 = 16,67%). A troca periódica continua entre 0,15 s e 0,4 s. Trocar Random Parts durante o uso descarta a parte atual e reaplica a regra no quadro seguinte; seleção vazia também persiste.
- O boneco deixa de exibir "Não altera a mira". A interface exercita o novo controle e a integração cobre proximidade, R15, distribuição e persistência.

## 2.18.5

- Painel de partes com o mesmo fundo do HUB, largura de 184 px e figura menor.
- A legenda mostra a quantidade de partes marcadas. Com Random Parts ligado, mostra a divisão percentual ilustrativa. A seleção permanece visual.

## 2.18.4

- O ícone de figura no grupo Aim abre uma prévia lateral com seis regiões e cores do tema. Os percentuais ilustram a divisão em partes iguais e não representam o comportamento da mira.
- Random Parts passou para baixo da figura e manteve sua configuração anterior e o suporte a Favoritos.

## 2.18.3

- As 11 barras mostram um cursor após o último dígito e no campo vazio. O indicador desaparece ao mover o cursor para dentro do número, selecionar texto ou sair da edição.

## 2.18.2

- Os números das 11 barras podem ser editados no ponto do clique, sem fundo, borda de foco ou seleção automática. A velocidade de voo mantém a posição do cursor ao ocultar o valor com Shift.

## 2.18.1

- As 11 barras aceitam digitação e arraste, com preenchimento contínuo de 6 px e área de interação de 24 px. Enter ou perda de foco confirma o valor dentro dos limites. Esc e texto inválido restauram o valor anterior.
- A velocidade normal do voo determina o valor com Shift. O deslocamento de ombro aceita vírgula e ponto decimal.

## 2.18.0

- Random Parts, Suavização e FOV aparecem diretamente abaixo de Aimbot e Aim Assist. Os três ajustes continuam iguais ao trocar de modo. Removidas as duas janelas de configuração de Aim.
- Perfis antigos usam o FOV e a suavização do modo ativo. Se ambos estiverem desligados, têm preferência os valores do Aimbot. O Easing antigo é convertido para a posição mais próxima da nova escala.
- A suíte de interface confere a ordem dos controles e a integração testa a migração e a persistência dos valores compartilhados.

## 2.17.0

- Combate → Aim tem duas linhas com atalhos e FOV independentes. Aimbot e Aim Assist alternam entre si e usam a mesma lista de exceções.
- Removidos Modo Legit, Cursor Aim e Ignorar Aliados da mira. Aliados marcados manualmente continuam excluídos. O atalho fica na própria linha de cada modo.
- Perfis da versão anterior transferem a suavidade do assistente e copiam o raio e o atalho compartilhados. O modo ativo é preservado.

## 2.16.0

- A lista de jogadores compartilha as marcações com o Aimbot. Aliados são excluídos. Um inimigo elegível tem prioridade mesmo quando a mira já acompanha um neutro.
- Pontos de 8 px no torso identificam aliados em azul e inimigos em vermelho. Com o ESP desligado, obstáculos entre câmera e torso ocultam o ponto. Voltar a Neutro ou sair da partida remove o marcador.
- Testes de integração e interface cobrem seleção, troca de alvo, marcações, oclusão, renascimento e remoção.

## 2.15.9

- Removidos o grupo Fling e o componente de servidor. Anti-Fling permanece em User → Proteção com a configuração anterior.

## 2.15.8

- Fling por contato substitui a seleção manual por um interruptor. Atualize o script do servidor junto com o painel.

## 2.15.7

- User mostra Fling abaixo de Proteção com lista de jogadores e botão de lançamento. O painel informa quando falta o serviço ou a permissão da conta. A autorização permanece no servidor.

## 2.15.6

- Menu e Minimizar ocultam a Outline junto com o painel principal. Reabrir o painel restaura a prévia apenas se a opção continuar marcada.

## 2.15.5

- Reconectar mantém Autoexecutar script na chegada, aceita a cópia local na pasta ShiKopo ou na raiz e informa quando a reabertura está indisponível.
- A fila usa um identificador por viagem. Testes cobrem duas reconexões, fila recusada e falha de teleporte.

## 2.15.4

- Adicionada a opção Cor do time nas configurações do ESP. Box, nomes, linhas e prévia seguem a equipe atual.
- A paleta manual e o RGB ficam bloqueados com aviso ao passar o mouse. Desligar a opção restaura as escolhas anteriores.

## 2.15.3

- A vinheta pertence apenas à abertura. Aumentar o volume do Roblox não dispara a música. Removidos o aviso para tirar o mudo e a espera de 15 segundos.
- Carregamento curto acompanha o tempo da abertura. A reprodução expira em seis segundos mesmo que a faixa trave.

## 2.15.2

- O Aimbot interrompe comandos para personagens mortos, substituídos ou fora do FOV no primeiro quadro em que detecta a mudança.
- O simulador implementa CFrame.Lerp e verifica a orientação da câmera e os erros de execução. A integração ganhou 14 casos.

## 2.15.1

- Configurações e backups usam a mesma validação antes de aplicar ou substituir dados. Atalhos inválidos retornam erro e versões futuras são preservadas.
- Favoritos inválidos abrem como lista vazia. A leitura elimina duplicatas e preserva a ordem válida.
- A suíte inclui seis regressões de persistência e o teste de instalação do painel pelo servidor.

## 2.15.0

- Adicionado painel móvel de jogadores com câmera de espectador e marcações pessoais de aliado e inimigo.

## 2.14.0

- Adicionado Anti-Fling local em User → Proteção, desligado por padrão. O histórico de movimento é descartado ao trocar de personagem.

## 2.13.4

- Reconectar continua quando a opção automática está indisponível e informa falhas imediatas do teleporte.

## 2.13.3

- Removidos o player manual e a categoria Acessibilidade de Configs. Favoritos continua na barra superior e o som de abertura permanece automático.

## 2.13.2

- Em Servidores, a opção Autoexecutar script fica abaixo de Reconectar, com um traço em L. O ajuste salvo permanece válido.

## 2.13.1

- A paleta ganhou o botão RGB com aviso ao passar o mouse. Cada componente recupera sua cor fixa ao desligar o ciclo.

## 2.13.0

- ESP ganhou um controle separado para Box. O nome permanece no tamanho 12.
- Box, nomes e linhas usam cores independentes, brancas por padrão. A paleta lateral aceita arraste e códigos hexadecimais. Os ajustes salvos também aparecem na Outline.

## 2.12.4

- A janela de ajustes de Ativar ESP (Box) passou de 414 para 320 px de largura, mantendo a altura e os espaçamentos.

## 2.12.3

- A caixa da Outline mantém a proporção do ESP quando o avatar fica de perfil.

## 2.12.2

- A Outline acompanha a caixa, a cor de equipe, o nome e tamanho, a vida, o traçador e o inventário do ESP. Desligar o ESP remove as marcações e mantém o avatar 3D.
- O enquadramento reserva espaço para os textos e para a barra de itens durante o giro.

## 2.12.1

- Outline ganha giro automático, controle manual nos dois eixos e retorno ao centro após quatro segundos sem arraste. O avatar aparece menor e a distância da câmera considera os acessórios durante o giro.
- Cabeçalho e bordas movem a janela. A passagem entre os lados de um obstáculo considera o ponto em que o usuário segurou o painel.

## 2.12.0

- Outline em Visual exibe o avatar local em uma janela 3D independente. A janela evita os painéis do Hub e muda de lado ao atravessar o obstáculo com o cursor.
- O enquadramento se adapta ao modelo e é atualizado no respawn e na troca de acessórios.

## 2.11.4

- Desbloquear FPS inicia desligado. O Hub tenta corrigir um limite inválido ou acima de 240 FPS herdado da sessão anterior e preserva limites positivos menores.
- A saída do jogador local também solicita a restauração do limite anterior. Uma leitura ausente deixa de bloquear o primeiro clique quando a escrita de 240 é aceita.

## 2.11.3

- A notificação de FPS e o console agora apresentam a mesma conclusão. Quando a média supera 240 FPS e a leitura do limite está ausente, a mensagem confirma a medição e omite o valor desconhecido.

## 2.11.2

- Corrigida a reversão indevida do pedido de FPS quando a leitura posterior fica indisponível e a média medida supera 240.
- A verificação de três segundos usa tempo transcorrido independente dos intervalos fornecidos pelo evento de renderização.

## 2.11.1

- Desbloquear FPS tolera uma leitura atrasada e pode solicitar um teto explícito de 480 FPS quando o pedido sem limite falhar.
- O console mostra pedidos, limites informados e a média medida separadamente. A opção volta a desligar quando não há confirmação.

## 2.11.0

- Interface simples de desempenho ligada por padrão e Desbloquear FPS desligado por padrão em Configs → Desempenho.
- Verificação do limite informado, medição independente por três segundos e restauração ao desligar ou descarregar.

## 2.10.3

- A abertura avisa quando detecta o volume geral do Roblox zerado. A música aguarda até 15 segundos pelo retorno do volume e depois fica disponível pelo player.

## 2.10.2

- O contador de FPS e ping acompanha a altura da barra superior. Ao arrastá-lo horizontalmente, atravesse a barra com o cursor para trocar de lado.

## 2.10.1

- Contador compacto de FPS e ping com cores independentes, atualização durante o jogo e posicionamento conforme o espaço livre da barra superior.

## 2.10.0

- Busca global pelo cabeçalho ou pela lupa. A navegação dá lugar a uma área preta com resultados interativos identificados pela categoria e página.
- Busca por nomes atuais e antigos, termos combinados, variações de acentuação e pequenos erros de digitação. Categorias correspondentes exibem todos os seus controles.
- O × da busca restaura a página anterior e preserva as alterações feitas nos resultados.

## 2.9.4

- A barra superior mantém Menu, Favoritos e Buscar. Removidos Centralizar e os atalhos de Configs e Música.
- O player abre em Configs → Acessibilidade → Música e tem um botão de fechar. A reprodução automática continua independente da janela.

## 2.9.3

- Os seis campos de atalho abrem um seletor de mouse animado na mesma lateral de Destinos. Clique na metade esquerda para M1 ou na direita para M2.
- Soltar cursor também aceita botões do mouse e restaura a escolha ao carregar os ajustes.

## 2.9.2

- Clique direito no campo remove o atalho diretamente. Clique esquerdo inicia a edição, que também aceita Esc e Backspace para limpar.
- A dica ao passar o mouse explica os dois cliques. Favoritos continua no nome do controle.

## 2.9.1

- O olho das quatro extensões usa uma adaptação local de [Eye Fill](https://icons.getbootstrap.com/icons/eye-fill/) com pupila branca. A área de clique permanece em 26 × 22 px.
- A extensão encaixa sem fresta no cabeçalho e arredonda apenas os dois cantos externos. Ao recolher, o HUD recupera o canto original.

## 2.9.0

- O olho junto de TP, Aimbot, Hitbox e AutoShot abre uma extensão animada para as listas. O painel acompanha o arraste, cresce com as opções e respeita as bordas. Tema e perfil permanecem em Configs.
- Esc ou Backspace durante a edição remove o atalho. A configuração salva diferencia atalhos removidos de valores ausentes. O menu nativo do Roblox ainda pode receber Esc.
- A tecla de disparo e o atalho de Aimbot exibem a mesma seleção.

## 2.8.1

- Fly acompanha a inclinação da câmera mesmo ao pairar. W avança na direção da mira, S recua e A/D deslocam lateralmente.
- O voo deixa de usar Espaço e Ctrl. A aceleração suaviza a velocidade sem atrasar a troca de direção. Soltar o movimento zera a velocidade alvo.
- Testes de subida, mergulho, voo nivelado, ré e rotação em repouso.

## 2.8.0

- Voo na aba User com atalho J configurável, suporte a Favoritos e controle exponencial de velocidade nos três pontos.
- Shift dobra a velocidade. O personagem permanece de pé e segue a direção horizontal da câmera.
- Testes de foco, diagonais, aceleração, configurações salvas, assento, respawn e encerramento.

## 2.7.17

- O menu Favoritar abre a 6 px do cursor e muda para cima quando falta espaço abaixo.
- A estrela ganhou uma área clicável de 36 × 36 px com fundo escuro ao passar o mouse e ao pressionar.

## 2.7.16

- Menu, Favoritos, Música e janelas de ajustes ganham uma entrada breve. As abas deslizam na direção da troca. Listas, dicas, seleção e menu de contexto também têm transições.
- A barra superior permanece disponível ao minimizar. Right Shift deixa de alternar o menu.
- Os testes interrompem entradas durante a animação e conferem a escala e a posição restauradas.

## 2.7.15

- Grupos sem moldura, abas com indicador fino e botões neutros. Os três temas destacam a seleção e o foco.
- Os controles usam Roboto regular e os títulos usam Gotham Medium. As caixas de seleção e o menu de três pontos mantêm as áreas de clique anteriores.
- Os rótulos foram encurtados. A busca reconhece também os nomes anteriores dos controles, e os identificadores de favoritos e configurações foram preservados.

## 2.7.14

- A música diminui de 00:16,5 até 00:19, para e libera o som. O botão Reproduzir reinicia a faixa em 00:13.

## 2.7.13

- Durante a abertura, o volume sobe de 10% a 30% em 1,5 s e volta a 10% em 3,5 s quando o HUD aparece.

## 2.7.12

- A faixa inicia e repete em 00:13. O volume sobe de 10% para 65% em 1,5 s durante a abertura e volta a 10% em 3,5 s quando o HUD aparece.

## 2.7.11

- A faixa começa em 00:08 e volta a esse ponto a cada repetição. Retomar continua do ponto da pausa.

## 2.7.10

- O player usa o áudio Roblox mono larp 333 (126967842691483). Foram removidos a leitura de faixas locais e o sincronizador do Windows.
- A reprodução mantém o loop, o ajuste manual e a queda de 100% para 15% em 3,5 segundos.

## Ferramentas do Windows

- Sync-Music.ps1 sincroniza o MP3 local entre pastas de trabalho usando um cache por usuário. Nenhum áudio é distribuído pelo repositório.

## 2.7.9

- Ao abrir o painel, a música passa de 100% para 15% em 3,5 segundos. A barra e o percentual acompanham a transição. O ajuste manual interrompe a queda no volume atual.

## 2.7.8

- O player continua em 100% durante a abertura e passa para 15% em 0,35 s quando o painel aparece.

## 2.7.7

- Cada execução começa com o player em 100%. Ao aparecer o painel, o volume diminui para 65% em 0,35 s.
- Os comandos manuais de volume interrompem a transição. O MP3 local tem prioridade sobre o ID opcional.

## 2.7.6

- A nota musical abre um player independente com pausa, retomada e volume de 0% a 100%.
- O áudio local ou autorizado inicia antes da tela de abertura quando disponível. O HUD continua funcionando sem a faixa.
- Fechar o player mantém a música. Descarregar o HUD destrói o som.

## 2.7.5

- O cartão de abertura substitui a confirmação manual e exibe o avanço da organização das abas. O painel e a barra aparecem automaticamente ao final.
- O stickerman ocupa o cartão e o cabeçalho. A arte em pixels vem incorporada ao script.
- Uma única notificação de atalho aparece após a abertura. Encerrar o HUD cancela a transição.

## 2.7.4

- As cinco listas de seleção múltipla aceitam cliques sucessivos sem fechar. Os nomes selecionados aparecem em rosa no topo.
- Um segundo clique desmarca e restaura a ordem original. A caixa resume o total e o último nome marcado.
- A seleção salva continua removível mesmo quando o nome sai da lista de origem.

## 2.7.3 · 17/12/2026

- O painel abre à direita com 456 px de largura e altura estável durante a navegação. Centralizar e arrastar continuam disponíveis.
- As duas colunas usam intervalos menores. Listas e ações adicionais têm uma linha própria.
- Novos testes cobrem a posição inicial e a altura das cinco abas com filtro vazio.

## 2.7.2 · 17/12/2026

- As abas ocupam toda a largura disponível após a remoção do contador de grupos.
- As listas destacam a opção atual ao selecionar, reabrir e atualizar valores por código.
- O simulador reproduz a propriedade booleana GuiButton.Selected para detectar conflitos de nome com o marcador.

## 2.7.1 · 17/12/2026

- O menu principal permanece atrás das janelas flutuantes. O painel arrastado conserva o foco até a soltura, o fechamento ou a perda de foco da janela do jogo.
- Cliques em áreas cobertas não iniciam outro arraste nem trazem a janela de trás para frente.
- A suíte verifica a ordem dos eventos em janelas sobrepostas, os dez submenus, Favoritos e o mini-HUD.

## 2.7.0 · 17/12/2026

- A barra superior ocupa 166 × 30 px e mostra os nomes dos cinco comandos ao passar o mouse. A posição acompanha o espaço livre do Roblox.
- A janela principal ajusta a altura à aba ativa, até 764 × 440 px. O cabeçalho e a navegação ocupam 80 px.
- Seletores, rótulos e botões de adicionar ficam na mesma linha. Listas sem itens deixam de reservar espaço para uma mensagem.

## 2.6.1 · 17/12/2026

- Corrigida a captura de atalhos interrompida por perda de foco, navegação e cliques já processados.
- Favoritos mantém o tamanho escolhido ao restaurar a resolução. O arraste termina ao perder foco ou fechar a janela e respeita entradas antigas sem controle disponível.
- Adicionados contador de favoritos visíveis e ação para limpar uma busca sem resultados. O filtro fecha diálogos de grupos que saíram da busca.
- Melhorado o contraste do teclado visual. A suíte cobre interrupções e alternância repetida de abas.

## 2.6.0 · 17/12/2026

- As cinco abas passam para uma faixa horizontal sob o cabeçalho. O perfil, a busca e a versão ficam no topo.
- As cinco páginas distribuem os grupos em duas colunas a partir de 776 px. A rolagem considera a maior altura e a busca aproveita a largura inteira quando resta apenas uma coluna.
- A aba User separa TP e Destino. Os 54 controles persistidos mantêm as chaves anteriores.
- Os testes verificam nove resoluções, o estado inicial das abas, a abertura de listas e a reorganização dos resultados.

## 2.5.0 · 17/12/2026

- Interruptores com indicador de estado e transição compartilhados por menu, subjanelas e Favoritos.
- Sliders com trilho fino, marcador e posição ajustada ao valor arredondado. O arraste é interrompido ao perder foco.
- Opções selecionadas ganham marcador. Setas, atalhos, campos e botões indicam abertura, captura, foco e pressão.
- Os testes conferem a posição do marcador e os estados dos componentes no simulador.

## 2.4.0 · 17/12/2026

- Barra superior com Menu, Favoritos, Buscar, Configs e Centralizar. Minimizar preserva a barra.
- Janelas compartilham a ordem de sobreposição e os limites de arraste. Perder o foco ou ocultar a janela encerra o arraste.
- A suíte de interface verifica os cinco comandos, a busca, a ordem das camadas e a geometria em sete resoluções.

## 2.3.0 · 17/12/2026

- Adicionada a seção Aparência em Configs. Iris, Jade e Rosa mudam os destaques do HUD e podem ser salvos na configuração.
- Cinco ícones locais substituem a numeração das abas. A busca ganhou contorno de foco e os grupos têm marcadores de seção.
- Unificadas a tipografia, as cores de estado e as transições de setas e interruptores. O teste de interface cobre a troca de tema e a leitura da configuração salva.

## 2.2.1 · 17/12/2026

- Removidos o menu flutuante de toque, a navegação superior e os gestos para dispositivos móveis. O painel de favoritos continua disponível.
- A barra lateral permanece fixa. Janelas pequenas usam a mesma interface de desktop em escala reduzida.
- Os testes agora simulam pressionamento, movimento e soltura do mouse e verificam o retorno pelo Right Shift.

## 2.2.0 · 17/12/2026

- Navegação lateral ou superior conforme a janela, filtro de grupos, realce da seleção e cabeçalho com contagem.
- Controles, listas e teclado virtual adaptados a telas pequenas. Áreas de arraste limitadas à tela e um painel de ajustes por vez.
- Correções no carregamento da tecla de cursor, na sincronização de favoritos e na remoção de opções dinâmicas.
- Nova suíte de eventos e geometria em `tests/integration/test_ui.lua`.

## 17/12/2026 — Organização dos fontes

- Separados runtime, módulos e interface em src/. A distribuição 2.1.2 permanece idêntica.
- Adicionada montagem reproduzível com conferência na suíte. Documentação em docs/, simuladores em tests/mocks/ e cenários em tests/integration/.

## Em estudo — nova interface do ShiKopo

- Adicionado protótipo visual com variantes Workspace e Compacto, inspirado nas referências fornecidas pelo proprietário.
- Fluxos demonstrativos para movimento, visuais, mundo, jogadores/NPCs/equipes, combate, biblioteca, perfis e opções.
- Validados os fluxos principais e 64 combinações de área, layout e largura, sem erros JavaScript ou transbordamento horizontal.
- Esta etapa altera apenas o protótipo e a documentação; o runtime Luau permanece na versão 2.1.2.


## 2.1.2 — 25/10/2026

- Arquivo principal renomeado de RespawnHUD.lua para ShiKopo.lua, refletindo o escopo completo do hub.
- Atualizados links, documentação, orientações de manutenção e caminhos padrão dos testes e benchmark.
- Reexecução após teleporte passa a usar ShiKopo/ShiKopo.lua; mantenha a cópia local desse arquivo atualizada.
- Validação completa preserva os 150 casos aprovados e a compilação dos quatro arquivos Lua.


## 2.1.1 — 25/10/2026

- Hub renomeado para ShiKopo no menu, boas-vindas, notificações, diagnóstico e nomes internos.
- Estado ativo exposto em ShiKopoRuntime/ShiKopoLoaded; nomes da interface e ações também atualizados.
- Configurações e favoritos passam a usar ShiKopo/, com importação dos arquivos antigos sem sobrescrever os atuais nem apagar os originais.
- Reexecução após teleporte usa ShiKopo/RespawnHUD.lua atualizado pelo usuário.
- Instância da marca anterior é encerrada antes da inicialização quando oferece limpeza.
- Testes e documentação atualizados; sete regressões adicionadas, totalizando 150 casos.
- Evidências anteriores preservadas como registro histórico; créditos de origem mantidos na documentação.


## Publicação completa — 25/10/2026

- Recuperados e publicados os 13 arquivos da suíte de testes que faltavam no GitHub.
- Reexecutados os 143 casos e a compilação nativa dos quatro fontes Lua.
- Publicadas evidências e comparação de contadores em reports/2026-10-25/.
- Corrigidos o repositório de destino e o fluxo de manutenção em AGENTS.md e .agents/rules/.
- GitHub definido pelo proprietário como fonte oficial das próximas alterações.
- O conteúdo do script já publicado é idêntico ao das duas cópias locais recebidas.

## 2.1.0 — 25/10/2026

- Corrigidas inicialização sem Drawing, chamada inexistente ao desligar Cursor Aim e variáveis de alvo com escopo errado.
- Criados runtime compartilhado, encerramento central e recuperação de falha na inicialização.
- Recursos passam a conectar atualizações somente enquanto necessários.
- Adicionados perfis Econômico, Equilibrado e Alta atualização, medição opcional e diagnóstico.
- Removida execução remota da animação inicial; reexecução após teleporte usa cópia local explícita.
- Implementados cache de jogadores/amizade, filtro de FOV antes de raycast e aquisição de alvo em frequência separada.
- Hitbox evita reescritas iguais, reduz frequência e preserva/restaura propriedades.
- TP restaura colisões e respawn cancela tarefas de personagem/estado anteriores.
- ESP aloca inventário sob demanda e atualiza sua lista em intervalo próprio.
- Minimapa usa consulta espacial limitada, orçamento de frames, cache e cancelamento.
- Corrigidos restauração do Shift Lock, entrada de teclado/mouse, liberação de cliques e dígitos do teclado virtual.
- Persistência ampliada para 53 controles, com atalhos, listas, tamanho de nomes e alvo do Auto Click.
- Adicionados validação, backup, recuperação e rollback de configurações; falhas deixam de ser anunciadas como sucesso completo.
- Corrigidos métodos ausentes em dropdowns e eliminação da redefinição de Input.
- Corrigida gestão de listeners no Click TP PL, favoritos, eventos de término de entrada e conclusão de tweens.
- Neve desligada por padrão, opcional e limitada.
- Validação de sintaxe usa compilador Luau nativo; ampliada suíte para 143 casos.
- Documentação atualizada para a arquitetura efetivamente entregue.

As correções foram feitas inicialmente em entrega local e depois publicadas em Zyntra074/ShiKopo. Não houve medição de ganho de FPS no Roblox.

