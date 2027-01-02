# Minimapa do ShiKopo 2.27.2

## Espectação

A galeria publica o jogador observado ao atribuir o alvo à câmera. O minimapa só usa essa origem se o humanoide atual estiver vivo e corresponder a `CameraSubject`. A troca de personagem invalida a consulta do terreno. O ponto do observado ocupa o centro e as setas de altura usam o Y dele como referência. Sem alvo válido, o mapa volta ao personagem local até a câmera acompanhar o novo personagem.

Ao espectar, o mapa usa uma orientação fixa para o terreno, os pontos e a seta local. O deslocamento da seta depende da diferença de posições no plano XZ entre você e o observado, multiplicada pela escala do mapa. Girar ou inclinar a câmera não afeta a seta. A rotação do ícone depende exclusivamente da direção horizontal do corpo no mundo, com −Z para cima e +X para a direita. A seta some fora do alcance ou sem personagem local vivo. A mira não é alterada na configuração.

## Controle pelo mouse

- A roda sobre o mapa reduz a distância em 10 studs por passo para frente e aumenta em 10 para trás. A distância vai de 50 a 500 studs do centro até a lateral. Fora do mapa, inclusive nos cantos transparentes do círculo, o evento segue para o jogo.
- Arraste os 8 px internos da borda para redimensionar entre 100 e 300 px. O contorno fica lilás nessa área. O lado oposto serve de referência e a posição é limitada à tela. No círculo, arraste radialmente. O interior move o mapa.
- **Travar (Não Arrastar)** impede mover e redimensionar. O zoom continua disponível. Perder o foco encerra o arraste.
- O mouse e os controles do painel usam as mesmas chaves `minimapZoom` e `minimapSize`. Salvar e carregar a configuração conserva os dois valores. Ao mudar o alcance, o mapa reprojeta as estruturas conhecidas enquanto aguarda a nova consulta.

A partir de 2.26.1, o minimapa lê a roda em `UserInputService.InputChanged`, inclusive quando a interface já processou a entrada. A posição do cursor, o formato do mapa, as janelas sobrepostas do Hub, o foco em campos de texto e o arraste determinam se o evento vale para o mapa. A ação em `ContextActionService` só controla a passagem do evento para a câmera. Assim, receber os dois sinais aplica o zoom uma única vez.

O ponto de 5 px usa primeiro a classificação pessoal de **Jogadores**, azul `#2887FF` para aliado ou vermelho `#FF2D2D` para inimigo. Ao remover a marca, o ponto volta à cor do time ou ao branco se não houver time. As setas de altura permanecem brancas em todos os níveis.

## Desenho e atualização

1. **Geometria** em `src/modules/visual/map_geometry.luau.inc`. Fora da espectação, a câmera define a base horizontal XZ nos dois modos. Na vertical, o eixo direito da câmera preserva a orientação do mapa. A mira fixa a seta de 11 × 13 px para cima. Com a mira desligada, a rotação da seta reflete o ângulo do corpo em relação à câmera. O eixo Y positivo indica altura. Cada peça recebe um retângulo orientado a partir dos três eixos da caixa projetada. A distância ao ponto mais próximo decide a interseção com o círculo. No quadrado, quatro eixos separadores testam inclusive paredes diagonais. O nível é relativo aos pés estimados pelo root, quadril e perna. A altura dos indicadores é a diferença entre os centros dos personagens.
2. **Consulta** em `map_survey.luau.inc`. Uma caixa de 24 studs de altura cobre a região visível e uma margem de movimento de até 24 studs. A consulta considera até quatro vezes o limite do perfil e, se saturar, repete perto do centro com até mais um limite. A filtragem cede a execução a cada 150 ou 160 candidatos. A lista ordenada só substitui a anterior ao terminar. Teleporte, troca de perfil, personagem ou escala de mundo invalidam a consulta anterior.
3. **Exibição** em `minimap.luau.inc`. No perfil equilibrado, a cada 50 ms são atualizados jogadores, orientação, recorte e estado das peças selecionadas. As paredes estáticas ficam numa camada que gira e se desloca em conjunto. Os elementos são reutilizados e até 48 novos retângulos de terreno podem ser criados por atualização. O limite de estruturas visíveis é de 150, 300 ou 600 conforme o perfil.

## Precisão e limites

A descoberta normalmente recomeça 0,5 s após a consulta anterior terminar, ou após 1 s quando vazia. O deslocamento pode antecipar essa consulta. Uma peça já conhecida que se move, desaparece ou fica invisível é reavaliada na atualização visual. Peças novas, anteriormente excluídas ou recém-carregadas dependem da próxima consulta.

Os tons consideram superfícies até 12 studs abaixo dos pés e distinguem pisos, plataformas, rampas, obstáculos e paredes. O algoritmo aproxima volumes com caixas. Não há identificação semântica dos cômodos ou reconstrução de malhas, buracos e terreno voxel. Avatares personalizados, saltos, plataformas muito finas e andares próximos podem alterar a classificação. O motor precisa disponibilizar as peças e permitir a consulta. Áreas densas podem omitir detalhes.

## Medição reproduzível da versão 2.25.0

Use o Luau 0.744 e o Python 3.12 descritos em [TEST_INFRA.md](TEST_INFRA.md). Extraia a versão anterior sem alterar a árvore de trabalho.

~~~powershell
python -c "import pathlib,subprocess; pathlib.Path('.test-results').mkdir(exist_ok=True); pathlib.Path('.test-results/base.lua').write_bytes(subprocess.check_output(['git','show','7de43a7:ShiKopo.lua']))"
python tests/benchmark_minimap.py .test-results/base.lua ShiKopo.lua
~~~

O benchmark inicializa o hub real em ambiente simulado, com 300 paredes visíveis e 40 jogadores. Para isolar o custo da atualização, fixa o tempo de jogo e mede com o relógio nativo a mediana de sete lotes de 100 chamadas, em ms por chamada. O segundo ensaio gira a câmera por 10 segundos simulados e conta eventos Changed nas 300 paredes e consultas espaciais. A camada comum e os marcadores não entram no contador de paredes.

| Métrica no simulador | 2.24.0 | 2.25.0 |
| --- | ---: | ---: |
| Mediana por atualização isolada, ms | 1,4802 | 0,6426 |
| Atualizações no segundo ensaio | 200 | 200 |
| Alterações nas paredes | 119.800 | 0 |
| Consultas espaciais | 1 | 18 |

A mediana exclui a descoberta espacial e o renderizador. O tempo depende da máquina. O resultado não mede o custo de GPU, o tempo total de quadro ou FPS no Roblox. Consulte o [registro](../reports/2.25.0-minimapa/benchmark.log).

Para validar no cliente, compare o minimapa desligado, só jogadores e jogadores com terreno no mesmo percurso, com o mesmo perfil e zoom. Inclua uma porta móvel, uma escada, um piso acima de outro e uma sala densa. Observe tempo de quadro, carregamento inicial e alinhamento dos dois formatos durante uma volta da câmera.
