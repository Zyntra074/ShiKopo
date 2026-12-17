# Revisão do HUD desktop · 2.6.1

A revisão partiu de d76457b. A suíte completa passou em nove etapas. Para repetir, consulte [a infraestrutura](../../docs/TEST_INFRA.md) e execute `python tests/run_all.py`. Consulte [os códigos de saída](results.json), [a integração](integration.log) e [os testes do HUD](ui.log).

## Regressões reproduzidas durante a revisão

| Cenário | Resultado após correção |
|---|---|
| Iniciar captura de atalho e perder foco | A captura termina e o rótulo anterior reaparece nos cinco atalhos. |
| Iniciar a reordenação duas vezes, perder foco e mover o ponteiro | O contorno desaparece e a ordem fica estável. |
| Reduzir a área para 568 × 320 e voltar a 1280 × 720 | Favoritos recupera a altura escolhida. |

A suíte também cobre o destino da reordenação com uma entrada antiga sem controle, a persistência da ordem, o cancelamento por clique já processado, a busca sem resultados e o fechamento de uma subjanela cujo grupo foi filtrado.

## Cobertura

Foram acionados sinais de 178 botões iniciais e 40 dinâmicos. Os testes exercitaram 54 controles e dez submenus. A geometria declarada foi verificada em nove resoluções. Em 100 trocas de aba com filtros longos e 20 reaberturas de Favoritos, a contagem dos quatro eventos globais de entrada monitorados permaneceu estável.

Em verificação visual complementar, um renderizador local aproximou a árvore da interface em 900 × 680, 776 × 600, 775 × 600 e 640 × 480. Foram 20 prévias das abas, 20 com listas, 20 de buscas vazias, 40 de diálogos e 4 de Favoritos. A rodada final não apontou avisos geométricos. O renderizador auxiliar é externo à suíte.

## Limites

O simulador dispara sinais diretamente e aplica o destino das animações sem medir duração. A revisão não executou a versão no Roblox. Permanecem sem confirmação a entrega real de cliques entre camadas, a legibilidade com DPI e UIScale, a fluidez e o custo por quadro.
