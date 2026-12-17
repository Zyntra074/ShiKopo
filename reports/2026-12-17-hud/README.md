# Verificação do ShiKopo 2.2.0

Em 17/12/2026, as nove etapas de `python tests/run_all.py` terminaram com código zero em Windows, Python 3.12.10, Lupa 2.8 e Luau 0.744. Consulte [resultados](results.json), [log de interface](ui.log) e [condições de reprodução](../../docs/TEST_INFRA.md).

O SHA-256 de `ShiKopo.lua` testado foi `48a758a016c24a5bc9703701da56ec4993ae8270bad7edf7623d35fc91599670`.

## Verificações executadas

| Área | Resultado no simulador |
|---|---|
| Montagem e sintaxe | Distribuição igual à montagem dos fontes. Dois testes de montagem, cinco arquivos compilados e 150 casos das suítes anteriores aprovados. |
| Navegação | Cinco abas, 17 grupos, dez subjanelas e 53 controles registrados exercitados. |
| Cliques | Os 169 objetos iniciais com listeners de clique receberam eventos. Mais 40 objetos dinâmicos receberam eventos nos cenários executados. |
| Listas | Mudanças tardias de tamanho em 31 áreas roláveis. Casos com lista vazia, duplicatas, remoção, seleção expirada e 30 opções. |
| Estado | Cinco atalhos, 14 favoritos, ordem salva, tecla de cursor após recarga, foco, minimizar, restaurar e encerramento. |
| Geometria | Limites e sobreposições selecionados em 1280×720, 1024×768, 640×480, 635×480, 568×320, 390×844 e 320×568. |

## Inspeção de layout

Durante a implementação, uma ferramenta local desenhou a árvore simulada com fontes Segoe e ícones aproximados. Foram 25 telas iniciais, 25 telas com abertura de seletores e 50 painéis de ajustes. As dimensões foram 820×600, 375×720, 320×640, 636×432 e 667×320. A última rodada não sinalizou colisões geométricas. A inspeção gráfica é separada da suíte automatizada.

A simulação dispara sinais diretamente. Ainda falta confirmar no cliente Roblox a prioridade de cliques entre camadas, as fontes reais, o recorte durante a rolagem, a entrada por toque e o comportamento do teclado virtual do dispositivo. Para repetir a inspeção, consulte a [matriz de revisão](../../docs/PESQUISA_HUD.md).
