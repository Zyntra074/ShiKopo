# ShiKopo 2.2.1 · Desktop

A execução de `python tests/run_all.py` em Windows com Python 3.12.10, Lupa 2.8 e Luau 0.744 passou nas nove etapas. Consulte os [resultados](results.json) e o [log da interface](ui.log).

O SHA-256 de `ShiKopo.lua` testado foi `5122728f1330d375fe5f5406283b9ceb358b27e28ff0e4558be3673b5654b574`.

A suíte verificou as cinco abas laterais, 17 grupos e 53 controles, além de acionar 168 botões iniciais e 40 dinâmicos. A tecla Right Shift restaurou o painel depois de minimizar. Os testes de arraste, reordenação e ajuste de valores usaram eventos de mouse. A simulação de toque não iniciou o arraste do painel nem alterou os sliders. Mesmo com uma tela sensível ao toque declarada pelo simulador, o botão móvel não foi criado.

O teste de geometria calculou a posição das abas e os limites do painel em 1920×1080, 1366×768, 1024×768, 800×600, 640×480, 635×431 e 568×320. O simulador não reproduz a renderização nem o encaminhamento físico dos cliques no cliente Roblox.
