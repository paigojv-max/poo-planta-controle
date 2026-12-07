# Evidências de implementação e validação

Este arquivo comprova itens de `requisitos.json`. O percentual de `make progresso`
mede itens validados do checklist; **não é nota acadêmica**.

## Como registrar

Um item só conta como `validado` se, além de `"estado": "validado"` no JSON,
existir aqui uma seção com cabeçalho no formato exato `## [ID] título`, onde `ID`
é o `id` do item, e com conteúdo não vazio. Sem isso, a ferramenta o trata como
`implementado` e aponta a inconsistência. Existir código ou arquivo relacionado
não basta: a seção deve mostrar como os critérios foram comprovados.

Modelo (o bloco abaixo é ignorado pela ferramenta):

```markdown
## [OBR-06.4] Repetição de ciclo não reemite comando

- Data: AAAA-MM-DD
- Critérios comprovados: ...
- Comando e resultado: `make test ETAPA=02` -> trecho da saída
- Arquivos/commits: tests/cpp/autorais_controle.cpp, commit abc1234
- Observações/lacunas: ...
```

## Registros

<!-- Acrescente as seções abaixo, uma por item validado. -->

## [OBR-05.1] Ler e validar planta.json

- Data: 2026-12-06
- Critérios comprovados: `ValidadorAquisicao::validar` confere versao (inteiro 1, não booleano), sessao, ciclo (>0), timestamp UTC, leituras, atuadores, ultimo_comando, erro_comando e motivo_seguro; na primeira violação lança `ErroControlador` e não devolve nenhum `DadosPlanta` parcial (nenhuma medição produzida).
- Comando e resultado: `make test ETAPA=00` -> `OK: ValidadorAquisicao, conversao, fronteiras e recusas` e `OK: LeitorPlanta, leitura, arquivo ausente e JSON invalido`; `Resumo: PASSOU`.
- Arquivos/commits: controlador/src/aquisicao/ValidadorAquisicao.cpp, controlador/src/aquisicao/LeitorPlanta.cpp, tests/cpp/autorais_validador_aquisicao.cpp, tests/cpp/autorais_leitor_planta.cpp; branch feat/controlador-aquisicao.
- Observações/lacunas: a preservação da telemetria anterior diante de entrada inválida é verificada no fluxo completo (feat/controlador-escrita).

## [OBR-02.1] Adquirir ao menos duas grandezas com tag, tipo, valor, unidade e status

- Data: 2026-12-06
- Critérios comprovados: o validador exige exatamente uma leitura `nivel` (unidade `%`) e uma `temperatura` (unidade `C`), cada uma com tag, tipo, valor finito em [0,100], unidade e status `operando`. Os testes recusam unidade trocada, tipo desconhecido, grandeza repetida, grandeza faltante, valor textual/booleano/nulo/infinito e sensor em falha.
- Comando e resultado: `make test ETAPA=00` -> `OK: ValidadorAquisicao, conversao, fronteiras e recusas`.
- Arquivos/commits: controlador/src/aquisicao/ValidadorAquisicao.cpp, tests/cpp/autorais_validador_aquisicao.cpp; branch feat/controlador-aquisicao.
- Observações/lacunas: o exemplo de telemetria com as duas grandezas será anexado quando o controlador publicar telemetria.json (feat/controlador-escrita).

## [OBR-03.2] Duas estratégias com comportamento distinto

- Data: 2026-12-06
- Critérios comprovados: para a mesma entrada (nível 57 %, temperatura 41 C, atuadores desligados), `ControleLigaDesliga` devolve (0, 0) por estar dentro da banda e `ControleProporcional` devolve (60, 45). A diferença está no algoritmo (histerese com memória da atuação observada × saída contínua saturada), não no nome.
- Comando e resultado: `make test ETAPA=00` -> `OK: Politicas liga/desliga e proporcional, decisoes distintas e fronteiras`.
- Arquivos/commits: controlador/src/controle/ControleLigaDesliga.cpp, controlador/src/controle/ControleProporcional.cpp, tests/cpp/autorais_politicas.cpp; branch feat/controlador-politicas.
- Observações/lacunas: nenhuma.

## [OBR-03.3] Escolha das estratégias justificada

- Data: 2026-12-06
- Critérios comprovados: a seção "7. Estratégias de controle (Strategy)" do README explica a motivação de cada política, a origem dos parâmetros (equilíbrio da dinâmica), quando as decisões diferem (dentro da banda), as desvantagens e a alternativa mais simples.
- Comando e resultado: revisão do README; o exemplo citado é verificado por `tests/cpp/autorais_politicas.cpp` (`make test ETAPA=00` PASSOU).
- Arquivos/commits: README.md §7; branch feat/controlador-politicas.
- Observações/lacunas: nenhuma.

## [OBR-03.4] Política testável sem Streamlit e sem números aleatórios

- Data: 2026-12-06
- Critérios comprovados: `tests/cpp/autorais_politicas.cpp` usa apenas valores fixos (nível, temperatura e atuação escolhidos) e uma `ConfiguracaoControle` montada no teste; não abre Streamlit, não lê arquivos e não sorteia números.
- Comando e resultado: `make test ETAPA=00` -> `OK: Politicas liga/desliga e proporcional, decisoes distintas e fronteiras`.
- Arquivos/commits: tests/cpp/autorais_politicas.cpp, tests/cpp/dados_teste.hpp; branch feat/controlador-politicas.
- Observações/lacunas: nenhuma.

## [OBR-10.3] Testes autorais: políticas com entradas conhecidas e decisões diferentes

- Data: 2026-12-06
- Critérios comprovados: cada política tem caso comum (erro zero devolve a base; abaixo da banda liga), fronteira (limites exatos da banda mantêm o estado; saída exatamente 0 e 100; saturação) e falha (aquisição sem temperatura é recusada; nome de política desconhecido é recusado). Estado preservado: a política copia a configuração e não muda se a configuração original for alterada depois; o proporcional não depende da atuação observada.
- Comando e resultado: `make test ETAPA=00` -> `OK: Politicas liga/desliga e proporcional, decisoes distintas e fronteiras`.
- Arquivos/commits: tests/cpp/autorais_politicas.cpp; branch feat/controlador-politicas.
- Observações/lacunas: a linha da matriz do README será escrita em docs/readme-entrega.

## [OBR-10.4] Testes autorais: limites da faixa de controle e preservação de estado

- Data: 2026-12-06
- Critérios comprovados: valores de fronteira escolhidos e não sorteados: banda 55/65 e 38/42 (inclusive) e logo além deles (54,9/65,1 e 37,9/42,1); saída exatamente 0 e 100 e saturação; medições 0 e 100. `ConfiguracaoControle` aceita setpoint/base 0 e 100 e banda 0, recusa -0,1, 100,1, ganho 0, NaN e infinito e preserva a malha anterior após a recusa.
- Comando e resultado: `make test ETAPA=00` -> `OK: Politicas ...` e `OK: ConfiguracaoControle, prazo de obsolescencia, malhas e fronteiras`.
- Arquivos/commits: tests/cpp/autorais_politicas.cpp, tests/cpp/autorais_configuracao.cpp; branch feat/controlador-politicas.
- Observações/lacunas: nenhuma.

## [OBR-07.1] Alarme 1 com regra e fronteira explícitas

- Data: 2026-12-06
- Critérios comprovados: regra `nível < 20 %` → `NIVEL_BAIXO` (aviso), documentada no README §5.1. Teste abaixo (19,99 → alarma), no limite (20,0 → não alarma) e acima (20,01 → não alarma).
- Comando e resultado: `make test ETAPA=00` -> `OK: Alarme, AnalisadorAlarmes e DiagnosticoAquisicao, regras e fronteiras`.
- Arquivos/commits: controlador/src/monitoramento/AnalisadorAlarmes.cpp, tests/cpp/autorais_alarmes.cpp; branch feat/controlador-alarmes.
- Observações/lacunas: a presença do alarme em telemetria.json é verificada em feat/controlador-escrita. Há ainda `NIVEL_ALTO` (> 90 %), testado da mesma forma.

## [OBR-07.2] Alarme 2 com regra e fronteira explícitas

- Data: 2026-12-06
- Critérios comprovados: regra `temperatura > 60 C` → `TEMPERATURA_ALTA` (crítico), documentada no README §5.1. Teste abaixo (59,99 → não alarma), no limite (60,0 → não alarma) e acima (60,01 → alarma).
- Comando e resultado: `make test ETAPA=00` -> `OK: Alarme, AnalisadorAlarmes e DiagnosticoAquisicao, regras e fronteiras`.
- Arquivos/commits: controlador/src/monitoramento/AnalisadorAlarmes.cpp, tests/cpp/autorais_alarmes.cpp; branch feat/controlador-alarmes.
- Observações/lacunas: a presença do alarme em telemetria.json é verificada em feat/controlador-escrita.

## [OBR-05.2] Produzir comando_planta.json conforme o contrato

- Data: 2026-12-07
- Critérios comprovados: `comando_planta.json` contém exatamente versao, sessao, id e os dois percentuais; o id cresce (`max(último emitido, ultimo_comando)+1`) e no máximo um comando é emitido por aquisição (`GerenciadorComando::podeEmitir`).
- Comando e resultado: `make test ETAPA=02` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 7 casos autorais Python`; `OK: PublicadorComando, PublicadorTelemetria e ConversorJson, formato do contrato`, `OK: GerenciadorComando, emissao, confirmacao, expiracao e ids`; o original `test_comando_aplicado_no_proximo_ciclo` passa com a planta real.
- Arquivos/commits: controlador/src/controle/GerenciadorComando.cpp, controlador/src/comunicacao/PublicadorComando.cpp, tests/cpp/autorais_gerenciador_comando.cpp, tests/cpp/autorais_publicadores.cpp; branch feat/controlador-escrita.
- Observações/lacunas: nenhuma.

## [OBR-05.3] Produzir telemetria.json preservando a origem e acrescentando alarmes

- Data: 2026-12-07
- Critérios comprovados: a telemetria copia versao, sessao, ciclo, timestamp, leituras, atuadores, ultimo_comando, erro_comando e motivo_seguro da aquisição validada e acrescenta `alarmes` (lista, vazia quando não há alarme), diagnóstico, idade, política e comandos.
- Comando e resultado: `make test ETAPA=02` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 7 casos autorais Python`; `OK: PublicadorComando, PublicadorTelemetria ...`; o original `test_aquisicao_preserva_origem_e_grandezas` passa.
- Arquivos/commits: controlador/src/comunicacao/ConversorJson.cpp, tests/cpp/autorais_publicadores.cpp; branch feat/controlador-escrita.
- Observações/lacunas: nenhuma.

## [OBR-05.4] Aguardar e mostrar a confirmação da planta

- Data: 2026-12-07
- Critérios comprovados: `ComandoAtuacao` nasce pendente e só é confirmado quando a planta informa `ultimo_comando >= id` numa aquisição seguinte; enquanto pendente, o controlador não emite outro comando (aguarda). A telemetria expõe `comando_avaliado.estado`.
- Comando e resultado: `make test ETAPA=02` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 7 casos autorais Python`; `OK: ControladorProcesso, ciclo completo, ...`; `test_comando_confirmado_altera_proxima_leitura` (planta real: confirmação e atuadores aplicados).
- Arquivos/commits: controlador/src/controle/GerenciadorComando.cpp, tests/cpp/autorais_controlador_processo.cpp, tests/autorais_integracao_controlador.py; branch feat/controlador-escrita.
- Observações/lacunas: a exibição da confirmação na tela fica para feat/supervisor-tela.

## [OBR-05.5] Escrita completa por arquivo temporário e substituição do destino

- Data: 2026-12-07
- Critérios comprovados: `escreverAtomicamente` grava um temporário no mesmo diretório e o renomeia sobre o destino; em falha remove o temporário e preserva o destino. Comando, telemetria e estado usam somente essa função.
- Comando e resultado: `make test ETAPA=02` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 7 casos autorais Python`; `OK: EscritaAtomica, publicacao completa, substituicao e falha` (diretório inexistente e destino ocupado por diretório).
- Arquivos/commits: controlador/src/comunicacao/EscritaAtomica.cpp, tests/cpp/autorais_escrita_atomica.cpp; branch feat/controlador-escrita.
- Observações/lacunas: não promete durabilidade diante de queda de energia (sem fsync), como o contrato admite.

## [OBR-06.1] Tratar arquivo ausente

- Data: 2026-12-07
- Critérios comprovados: sem planta.json: código 1, diagnóstico `ausente`, nenhum arquivo criado e nenhum comando novo.
- Comando e resultado: `make test ETAPA=02` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 7 casos autorais Python`; `OK: ControladorProcesso ...` (diretório temporário vazio); o original `test_arquivo_ausente_sinaliza_falha` passa.
- Arquivos/commits: controlador/src/controle/ControladorProcesso.cpp, tests/cpp/autorais_controlador_processo.cpp; branch feat/controlador-escrita.
- Observações/lacunas: nenhuma.

## [OBR-06.2] Tratar JSON inválido e recuperar

- Data: 2026-12-07
- Critérios comprovados: JSON truncado é recusado (código 2) sem alterar telemetria e comando; ao voltar um arquivo válido, o mesmo objeto `ControladorProcesso` (e o binário na execução seguinte) retoma sem reinício.
- Comando e resultado: `make test ETAPA=02` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 7 casos autorais Python`; `OK: ControladorProcesso ...`; `test_arquivo_invalido_e_recuperacao`; o original `test_entrada_invalida_nao_vira_telemetria_nova` passa.
- Arquivos/commits: tests/cpp/autorais_controlador_processo.cpp, tests/autorais_integracao_controlador.py; branch feat/controlador-escrita.
- Observações/lacunas: nenhuma.

## [OBR-06.3] Tratar unidade ou tipo incompatível

- Data: 2026-12-07
- Critérios comprovados: unidade trocada (nível em C, temperatura em %) e tipo desconhecido são recusados pelo validador; no fluxo completo, o controlador retorna 2 e registra o motivo na saída de erro (`[invalida] aquisicao invalida: unidade incompativel ...`).
- Comando e resultado: `make test ETAPA=02` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 7 casos autorais Python`; `OK: ValidadorAquisicao ...` e `OK: ControladorProcesso ...` (unidade trocada preserva telemetria e comando).
- Arquivos/commits: controlador/src/aquisicao/ValidadorAquisicao.cpp, tests/cpp/autorais_validador_aquisicao.cpp, tests/cpp/autorais_controlador_processo.cpp; branch feat/controlador-escrita.
- Observações/lacunas: nenhuma.

## [OBR-06.4] Repetição de ciclo não reemite comando

- Data: 2026-12-07
- Critérios comprovados: reler a mesma sessão/ciclo classifica a aquisição como `repetido`: nenhum comando, nenhum id novo e nenhuma telemetria republicada (conteúdo idêntico).
- Comando e resultado: `make test ETAPA=02` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 7 casos autorais Python`; `OK: EstadoControlador e RastreadorCiclo ...`, `OK: ControladorProcesso ...`; o original `test_mesmo_ciclo_nao_gera_novo_comando` passa.
- Arquivos/commits: controlador/src/controle/RastreadorCiclo.cpp, tests/cpp/autorais_rastreador_ciclo.cpp; branch feat/controlador-escrita.
- Observações/lacunas: nenhuma.

## [OBR-06.5] Reinício da planta (nova sessão)

- Data: 2026-12-07
- Critérios comprovados: sessão diferente é `NovaSessao` mesmo com ciclo menor; `EstadoControlador::reiniciarSessao` zera o ciclo e descarta o comando, e o próximo id volta a 1.
- Comando e resultado: `make test ETAPA=02` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 7 casos autorais Python`; `OK: EstadoControlador e RastreadorCiclo ...`, `OK: ControladorProcesso ...`; `test_reinicio_da_planta_reinicia_ids` (a nova planta aceita o id 1).
- Arquivos/commits: controlador/src/controle/RastreadorCiclo.cpp, controlador/src/modelos/EstadoControlador.cpp, tests/autorais_integracao_controlador.py; branch feat/controlador-escrita.
- Observações/lacunas: nenhuma.

## [OBR-06.6] Tratar dados antigos

- Data: 2026-12-07
- Critérios comprovados: aquisição com idade > 10 s é marcada `obsoleta` (telemetria com `AQUISICAO_OBSOLETA` e sem comando). Fronteira testada com relógio fixo: idade 10 → ok; 11 → obsoleta.
- Comando e resultado: `make test ETAPA=02` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 7 casos autorais Python`; `OK: Alarme, AnalisadorAlarmes e DiagnosticoAquisicao ...`, `OK: ConfiguracaoControle ...`, `OK: ControladorProcesso ...`.
- Arquivos/commits: controlador/src/monitoramento/AnalisadorAlarmes.cpp, tests/cpp/autorais_alarmes.cpp, tests/cpp/autorais_controlador_processo.cpp; branch feat/controlador-escrita.
- Observações/lacunas: nenhuma.

## [OBR-06.7] Leituras inválidas não viram medições novas

- Data: 2026-12-07
- Critérios comprovados: após entrada inválida, `telemetria.json` e `comando_planta.json` continuam byte a byte iguais aos anteriores; o validador não devolve medição parcial.
- Comando e resultado: `make test ETAPA=02` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 7 casos autorais Python`; `OK: ControladorProcesso ...` (compara o conteúdo antes e depois).
- Arquivos/commits: tests/cpp/autorais_controlador_processo.cpp; branch feat/controlador-escrita.
- Observações/lacunas: nenhuma.

## [OBR-02.2] Representar ao menos dois atuadores

- Data: 2026-12-07
- Critérios comprovados: o comando carrega bomba e aquecedor; `Atuadores` recusa valores fora de [0,100], NaN e infinito (exceção explícita); 0 e 100 são aceitos; as políticas saturam em [0,100].
- Comando e resultado: `make test ETAPA=02` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 7 casos autorais Python`; `OK: Leitura, Atuadores e DadosPlanta ...`, `OK: Politicas ...`, `OK: PublicadorComando ...`.
- Arquivos/commits: controlador/src/modelos/Atuadores.cpp, tests/cpp/autorais_modelos_aquisicao.cpp; branch feat/controlador-escrita.
- Observações/lacunas: nenhuma.

## [OBR-03.1] Interface de política de controle

- Data: 2026-12-07
- Critérios comprovados: `PoliticaControle` é classe abstrata com `decidir`; `ControladorProcesso` guarda apenas `const PoliticaControle&` e só `criarPolitica` conhece as classes concretas.
- Comando e resultado: `make test ETAPA=02` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 7 casos autorais Python`; `OK: ControladorProcesso ...` executa o mesmo fluxo com as duas políticas.
- Arquivos/commits: controlador/include/controle/PoliticaControle.hpp, controlador/include/controle/ControladorProcesso.hpp; branch feat/controlador-escrita.
- Observações/lacunas: nenhuma.

## [OBR-04.1] Padrão Strategy aplicado à política

- Data: 2026-12-07
- Critérios comprovados: contexto `ControladorProcesso`, interface `PoliticaControle` e estratégias `ControleLigaDesliga`/`ControleProporcional` identificados no código e no README §9.
- Comando e resultado: `make test ETAPA=02` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 7 casos autorais Python`; `OK: Politicas ...`, `OK: ControladorProcesso ...`.
- Arquivos/commits: controlador/include/controle/*.hpp, README.md §9; branch feat/controlador-escrita.
- Observações/lacunas: o diagrama UML será incluído em docs/readme-entrega.

## [OBR-04.2] Segundo padrão (Command, Repository, Observer ou outro justificado) implementado

- Data: 2026-12-07
- Critérios comprovados: Command: `ComandoAtuacao` dá identidade (id, sessão, ciclo de emissão) e estado a cada solicitação, e `GerenciadorComando` a confirma ou expira; tem papel real no fluxo (aguardar confirmação). Repository: `ArmazenamentoEstado`. Ambos têm testes próprios.
- Comando e resultado: `make test ETAPA=02` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 7 casos autorais Python`; `OK: ComandoAtuacao ...`, `OK: GerenciadorComando ...`, `OK: ArmazenamentoEstado ...`.
- Arquivos/commits: controlador/src/modelos/ComandoAtuacao.cpp, controlador/src/controle/GerenciadorComando.cpp, controlador/src/comunicacao/ArmazenamentoEstado.cpp; branch feat/controlador-escrita.
- Observações/lacunas: nenhuma.

## [OBR-04.3] Padrões explicados: problema resolvido, classes, testes e alternativa mais simples

- Data: 2026-12-07
- Critérios comprovados: README §9 descreve, para Strategy, Command e Repository, o problema, as classes, os testes e a alternativa mais simples (com o motivo da rejeição).
- Comando e resultado: `make test ETAPA=02` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 7 casos autorais Python`; revisão do README; os testes citados passam.
- Arquivos/commits: README.md §9; branch feat/controlador-escrita.
- Observações/lacunas: nenhuma.
- Revisão 2026-12-07: rebaixado de validado para implementado; comprovado por revisão do README; a evidência não nomeia o teste que cobre a documentação dos padrões.

## [OBR-10.1] Testes autorais C++ dos objetos criados, ligados ao make test

- Data: 2026-12-07
- Critérios comprovados: 17 executáveis `tests/cpp/autorais_*.cpp` verificam resultados (valores, estados, exceções e categorias) e ligam apenas a biblioteca do controlador, sem o `main.cpp`, conforme o Makefile.
- Comando e resultado: `make test ETAPA=02` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 7 casos autorais Python`; saída lista `AUTORAL C++: build/autorais/...` e `OK: ...` para cada um.
- Arquivos/commits: tests/cpp/; branch feat/controlador-escrita.
- Observações/lacunas: nenhuma.

## [OBR-10.5] Testes autorais: recusa de leitura inválida e dados antigos

- Data: 2026-12-07
- Critérios comprovados: recusa de leitura inválida (validador, controlador e binário) com estado preservado; dados antigos marcados como obsoletos, com fronteira 10/11 s e sem comando.
- Comando e resultado: `make test ETAPA=02` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 7 casos autorais Python`; `OK: ValidadorAquisicao ...`, `OK: ControladorProcesso ...`, `OK: Alarme ...`.
- Arquivos/commits: tests/cpp/autorais_validador_aquisicao.cpp, tests/cpp/autorais_controlador_processo.cpp, tests/cpp/autorais_alarmes.cpp; branch feat/controlador-escrita.
- Observações/lacunas: nenhuma.

## [OBR-10.6] Testes autorais: emissão, confirmação e expiração de comando

- Data: 2026-12-07
- Critérios comprovados: emissão (id 1, um por ciclo), confirmação (`ultimo_comando >= id`), expiração (4 ciclos → pendente; 5 → expirado; também com timeout 1) e não renovação ao reler o ciclo.
- Comando e resultado: `make test ETAPA=02` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 7 casos autorais Python`; `OK: GerenciadorComando ...`, `OK: ControladorProcesso ...`; `test_comando_nao_confirmado_expira_apos_cinco_ciclos` (planta real: pendente ×4, expirado, id 2).
- Arquivos/commits: tests/cpp/autorais_gerenciador_comando.cpp, tests/autorais_integracao_controlador.py; branch feat/controlador-escrita.
- Observações/lacunas: nenhuma.

## [OBR-10.7] Testes autorais: reinício de sessão e recuperação de arquivo inválido

- Data: 2026-12-07
- Critérios comprovados: reinício de sessão e recuperação de arquivo inválido (planta.json e controlador_estado.json corrompidos) exercitados em diretório temporário, em C++ e com o binário.
- Comando e resultado: `make test ETAPA=02` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 7 casos autorais Python`; `OK: ControladorProcesso ...`, `OK: ArmazenamentoEstado ...`; `test_reinicio_da_planta_reinicia_ids`, `test_arquivo_invalido_e_recuperacao`.
- Arquivos/commits: tests/cpp/autorais_controlador_processo.cpp, tests/cpp/autorais_armazenamento_estado.cpp, tests/autorais_integracao_controlador.py; branch feat/controlador-escrita.
- Observações/lacunas: nenhuma.

## [OBR-08.1] Tela mostra leituras com unidades

- Data: 2026-12-07
- Critérios comprovados: a tabela (`st.dataframe`) mostra tag, grandeza, valor e unidade de cada leitura, alimentada só por `telemetria.json` via `ServicoSupervisor`.
- Comando e resultado: `make test ETAPA=03 PYTHON=.venv/bin/python` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 28 casos autorais Python`; `test_caminho_completo_ate_a_tela` (valor publicado pelo controlador aparece na tabela com %), `test_tabela_series_e_texto_do_comando`; o original `test_apresenta_leitura_do_controlador` passa.
- Arquivos/commits: supervisor/interface/componentes.py, tests/autorais_supervisor_tela.py; branch feat/supervisor-tela.
- Observações/lacunas: capturas de tela serão feitas na demonstração.
- Revisão 2026-12-07: rebaixado de validado para implementado; a captura da tela (evidência esperada) ainda não existe.

## [OBR-08.2] Tela mostra atuação observada

- Data: 2026-12-07
- Critérios comprovados: métricas `Bomba (observada)` e `Aquecedor (observado)` com os percentuais de `atuadores` da telemetria.
- Comando e resultado: `make test ETAPA=03 PYTHON=.venv/bin/python` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 28 casos autorais Python`; `test_caminho_completo_ate_a_tela`.
- Arquivos/commits: supervisor/interface/componentes.py (`mostrar_atuacao`); branch feat/supervisor-tela.
- Observações/lacunas: nenhuma.

## [OBR-08.3] Tela mostra confirmação do comando

- Data: 2026-12-07
- Critérios comprovados: métrica `Último comando confirmado` (= `ultimo_comando`), texto do comando avaliado com o estado (`confirmado`) e aviso com `erro_comando`/`motivo_seguro`.
- Comando e resultado: `make test ETAPA=03 PYTHON=.venv/bin/python` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 28 casos autorais Python`; `test_caminho_completo_ate_a_tela` (confirmado e métrica iguais à telemetria), `test_sem_alarmes_e_estado_seguro`.
- Arquivos/commits: supervisor/interface/componentes.py, tests/autorais_supervisor_tela.py; branch feat/supervisor-tela.
- Observações/lacunas: nenhuma.

## [OBR-08.4] Tela mostra alarmes

- Data: 2026-12-07
- Critérios comprovados: cada alarme ativo aparece (crítico como `st.error`, aviso como `st.warning`); sem alarmes aparece `Nenhum alarme ativo.`.
- Comando e resultado: `make test ETAPA=03 PYTHON=.venv/bin/python` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 28 casos autorais Python`; `test_alarme_e_dado_obsoleto_visiveis`, `test_sem_alarmes_e_estado_seguro`.
- Arquivos/commits: supervisor/interface/componentes.py (`mostrar_alarmes`), tests/autorais_supervisor_tela.py; branch feat/supervisor-tela.
- Observações/lacunas: nenhuma.

## [OBR-08.5] Tela mostra idade da aquisição

- Data: 2026-12-07
- Critérios comprovados: idade = agora − timestamp UTC (`DiagnosticoAquisicao`, relógio injetável); idade > 10 s gera aviso de obsolescência; fronteira testada em 10 (ok) e 10,5/11 (obsoleta).
- Comando e resultado: `make test ETAPA=03 PYTHON=.venv/bin/python` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 28 casos autorais Python`; `test_idade_e_fronteira_do_prazo`, `test_alarme_e_dado_obsoleto_visiveis`.
- Arquivos/commits: supervisor/diagnostico_aquisicao.py, tests/autorais_supervisor_servico.py; branch feat/supervisor-tela.
- Observações/lacunas: nenhuma.

## [OBR-08.6] Gráficos das duas grandezas

- Data: 2026-12-07
- Critérios comprovados: dois `st.line_chart`, nível (%) e temperatura (C) por ciclo, a partir do histórico do repositório (sessão atual).
- Comando e resultado: `make test ETAPA=03 PYTHON=.venv/bin/python` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 28 casos autorais Python`; `test_caminho_completo_ate_a_tela` (2 gráficos), `test_tabela_series_e_texto_do_comando` (séries por ciclo).
- Arquivos/commits: supervisor/interface/componentes.py (`mostrar_graficos`, `serie_grandeza`); branch feat/supervisor-tela.
- Observações/lacunas: nesta branch o histórico fica em memória; o SQLite entra em feat/supervisor-historico.

## [OBR-08.7] Supervisório não recalcula a política nem escreve na planta

- Data: 2026-12-07
- Critérios comprovados: `supervisor/` não contém setpoints, ganhos ou cálculo de atuação; só lê `telemetria.json`. O teste compara os arquivos do diretório de integração antes e depois da tela: nada é criado ou alterado.
- Comando e resultado: `make test ETAPA=03 PYTHON=.venv/bin/python` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 28 casos autorais Python`; `test_caminho_completo_ate_a_tela`.
- Arquivos/commits: supervisor/, tests/autorais_supervisor_tela.py; branch feat/supervisor-tela.
- Observações/lacunas: nenhuma.

## [OBR-07.3] Diagnóstico de aquisição indisponível ou obsoleta

- Data: 2026-12-07
- Critérios comprovados: o diagnóstico distingue indisponível (`ausente`: sem arquivo; no controlador, código 1 sem telemetria nova) de `obsoleta` (idade > 10 s). `obsoleta` aparece na telemetria (`diagnostico` e alarme `AQUISICAO_OBSOLETA`) e na tela; `ausente`/`invalida` aparecem na tela.
- Comando e resultado: `make test ETAPA=03 PYTHON=.venv/bin/python` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 28 casos autorais Python`; `OK: ControladorProcesso ...`, `test_falhas`, `test_ausente_nao_registra`; o original `test_ausencia_e_json_invalido_sao_visiveis` passa.
- Arquivos/commits: controlador/src/monitoramento/AnalisadorAlarmes.cpp, supervisor/diagnostico_aquisicao.py; branch feat/supervisor-tela.
- Observações/lacunas: nenhuma.

## [OBR-10.9] Teste autoral de caminho completo: planta → telemetria → tela

- Data: 2026-12-07
- Critérios comprovados: semente fixa (Planta seed=3) e diretório temporário: planta → `build/controlador --uma-vez` (2 ciclos) → `telemetria.json` → AppTest; o valor de nível publicado aparece na tabela da tela.
- Comando e resultado: `make test ETAPA=03 PYTHON=.venv/bin/python` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 28 casos autorais Python`; `test_caminho_completo_ate_a_tela`.
- Arquivos/commits: tests/autorais_supervisor_tela.py; branch feat/supervisor-tela.
- Observações/lacunas: nenhuma.

## [OBR-10.2] Testes autorais Python dos objetos criados, ligados ao make test

- Data: 2026-12-07
- Critérios comprovados: `tests/autorais_*.py` (28 casos) importam os objetos reais (validador, leitor, diagnóstico, repositório, serviço, componentes, app) e verificam resultados; o `make test` os descobre por `unittest`.
- Comando e resultado: `make test ETAPA=03 PYTHON=.venv/bin/python` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 28 casos autorais Python`; a saída lista `test_* (autorais_supervisor_...)` com `ok`.
- Arquivos/commits: tests/autorais_supervisor_validacao.py, tests/autorais_supervisor_servico.py, tests/autorais_supervisor_tela.py, tests/autorais_integracao_controlador.py; branch feat/supervisor-tela.
- Observações/lacunas: nenhuma.

## [OBR-01.2] Único escritor por arquivo (planta.json, comando_planta.json, telemetria.json)

- Data: 2026-12-07
- Critérios comprovados: planta escreve só planta.json; o controlador escreve comando_planta.json, telemetria.json e o próprio controlador_estado.json (permitido pelo contrato §3), sempre por `escreverAtomicamente`; o supervisor não escreve em `dados/` (verificado) e grava o histórico fora dele (`POO_HISTORICO`).
- Comando e resultado: `make test ETAPA=03 PYTHON=.venv/bin/python` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 28 casos autorais Python`; `test_caminho_completo_ate_a_tela` (diretório de integração inalterado).
- Arquivos/commits: controlador/src/controle/ControladorProcesso.cpp, supervisor/configuracao.py; branch feat/supervisor-tela.
- Observações/lacunas: nenhuma.

## [OBR-09.1] Histórico persistido em SQLite

- Data: 2026-12-07
- Critérios comprovados: `RepositorioHistoricoSqlite` cria o banco (e o diretório) e é consultável sem a tela, inclusive por SQL direto.
- Comando e resultado: `make test ETAPA=03 PYTHON=.venv/bin/python` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 38 casos autorais Python`; `test_cria_banco_e_deduplica_por_sessao_ciclo`, `test_persiste_entre_instancias_e_consultavel_por_sql`.
- Arquivos/commits: supervisor/repositorio_sqlite.py, tests/autorais_supervisor_historico.py; branch feat/supervisor-historico.
- Observações/lacunas: nenhuma.

## [OBR-09.2] Deduplicação por sessão/ciclo

- Data: 2026-12-07
- Critérios comprovados: mesma sessão/ciclo gravada duas vezes (inclusive com outro timestamp) resulta em um registro; mesmo ciclo em sessão diferente e ciclos diferentes no mesmo segundo são registros distintos (`UNIQUE(sessao, ciclo)`).
- Comando e resultado: `make test ETAPA=03 PYTHON=.venv/bin/python` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 38 casos autorais Python`; `test_cria_banco_e_deduplica_por_sessao_ciclo` (contagem 3).
- Arquivos/commits: supervisor/repositorio_sqlite.py, tests/autorais_supervisor_historico.py; branch feat/supervisor-historico.
- Observações/lacunas: nenhuma.

## [OBR-09.3] Atualizar a tela não duplica registros

- Data: 2026-12-07
- Critérios comprovados: cinco atualizações do serviço com a mesma telemetria mantêm 1 registro; várias execuções do script Streamlit (AppTest) com a mesma telemetria mantêm a contagem.
- Comando e resultado: `make test ETAPA=03 PYTHON=.venv/bin/python` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 38 casos autorais Python`; `test_atualizacoes_repetidas_nao_duplicam`, `test_reexecutar_e_reiniciar_a_tela_preserva_sem_duplicar`.
- Arquivos/commits: supervisor/servico_supervisor.py, supervisor/app.py, tests/autorais_supervisor_historico.py; branch feat/supervisor-historico.
- Observações/lacunas: nenhuma.

## [OBR-09.4] Exportação CSV com os dados consultados

- Data: 2026-12-07
- Critérios comprovados: `ExportadorCsv.gerar` usa as mesmas linhas (`ExportadorCsv.linhas`) da tabela exibida; cabeçalho com unidades (`nivel_pct`, `temperatura_C`, ...); vírgulas e aspas escapadas; CSV vazio tem só o cabeçalho.
- Comando e resultado: `make test ETAPA=03 PYTHON=.venv/bin/python` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 38 casos autorais Python`; `test_csv_tem_exatamente_os_registros_consultados`, `test_csv_vazio_e_texto_com_virgula`; a tela mostra o botão `Exportar CSV`.
- Arquivos/commits: supervisor/exportador_csv.py, supervisor/interface/componentes.py, tests/autorais_supervisor_historico.py; branch feat/supervisor-historico.
- Observações/lacunas: arquivo exportado de exemplo será gerado na demonstração.
- Revisão 2026-12-07: rebaixado de validado para implementado; o arquivo CSV exportado de exemplo (evidência esperada) ainda não existe.

## [OBR-09.5] Histórico permanece após reiniciar a tela

- Data: 2026-12-07
- Critérios comprovados: uma nova instância do app (AppTest) com o mesmo banco mostra os ciclos 1 e 2 registrados pela instância anterior, sem duplicar.
- Comando e resultado: `make test ETAPA=03 PYTHON=.venv/bin/python` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 38 casos autorais Python`; `test_reexecutar_e_reiniciar_a_tela_preserva_sem_duplicar`.
- Arquivos/commits: supervisor/app.py, tests/autorais_supervisor_historico.py; branch feat/supervisor-historico.
- Observações/lacunas: captura antes/depois do reinício na demonstração.
- Revisão 2026-12-07: rebaixado de validado para implementado; a captura antes e depois do reinício (evidência esperada) ainda não existe.

## [OBR-10.8] Testes autorais: persistência e consulta em SQLite sem duplicar

- Data: 2026-12-07
- Critérios comprovados: banco temporário: inserção repetida devolve False, consulta devolve o registro idêntico ao original, ordem e limite corretos, persistência entre instâncias e erro de persistência para registro corrompido ou arquivo que não é banco.
- Comando e resultado: `make test ETAPA=03 PYTHON=.venv/bin/python` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 38 casos autorais Python`; `TestRepositorioHistoricoSqlite` (4 casos).
- Arquivos/commits: tests/autorais_supervisor_historico.py; branch feat/supervisor-historico.
- Observações/lacunas: nenhuma.

## [OBR-10.10] make test passa na etapa final com ETAPA=03

- Data: 2026-12-07
- Critérios comprovados: `make test` com `ETAPA_ATUAL=03` termina com PASSOU, incluindo as regressões das etapas 00–02 (planta, contrato do controlador) e o contrato da etapa 03 (supervisor).
- Comando e resultado: `make test ETAPA=03 PYTHON=.venv/bin/python` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 38 casos autorais Python`; 57 testes: 12 da planta, 5 do controlador, 2 do supervisor e 38 autorais Python, além de 17 executáveis C++.
- Arquivos/commits: ETAPA_ATUAL, tests/; branch feat/supervisor-historico.
- Observações/lacunas: o link da CI do commit final depende de push (não realizado nesta tarefa).
- Revisão 2026-12-07: rebaixado de validado para implementado; o link da CI do commit final (evidência esperada) ainda não existe.

## [OBR-01.1] Planta, controlador C++ e supervisório rodam em processos separados

- Data: 2026-12-07
- Critérios comprovados: planta (`python3 -m planta.simulador`), controlador (`build/controlador` contínuo) e supervisório (`streamlit run supervisor/app.py`) executados como três processos independentes, comunicando-se só por arquivos em `dados/`; nenhum importa ou chama o outro (o controlador é C++; o supervisório importa apenas `supervisor.*`).
- Comando e resultado: execução manual em diretório temporário: planta com 12 passos e intervalo 0,5 s, controlador com intervalo 0,25 s e Streamlit headless (`/_stcore/health` → `ok`). O controlador começou com `[ausente]`, recuperou-se, emitiu 12 comandos e a planta confirmou até `ack=11` com nível ≈ 59,9 %. Em `dados/` ficaram só planta.json, comando_planta.json, controlador_estado.json e telemetria.json.
- Arquivos/commits: README.md §3; branch docs/readme-entrega.
- Observações/lacunas: capturas da execução serão feitas na demonstração.
- Revisão 2026-12-07: rebaixado de validado para implementado; sem teste nomeado; a execução manual não teve a saída dos três comandos registrada (evidência esperada) e as capturas ainda não existem.

## [OBR-02.3] Cenário documentado: problema, grandezas, unidades, atuadores, objetivo, estados, alarmes e limites

- Data: 2026-12-07
- Critérios comprovados: README §1 cobre problema, grandezas, unidades, atuadores, objetivo de controle, estados, alarmes e limites da simulação; usa o tanque fornecido sem alterar o envelope.
- Comando e resultado: revisão do README.
- Arquivos/commits: README.md §1; branch docs/readme-entrega.
- Observações/lacunas: nenhuma.
- Revisão 2026-12-07: rebaixado de validado para implementado; comprovado só por revisão do README; sem teste nomeado, comando e resultado.

## [OBR-06.8] Prazo de dados antigos e recuperação documentados no README

- Data: 2026-12-07
- Critérios comprovados: README §6: prazo de 10 s (fronteira inclusive), comportamento e recuperação de controlador, planta e supervisório, e aviso explícito de que o histórico não é sem perdas.
- Comando e resultado: revisão do README; o comportamento descrito é verificado pelos testes de ControladorProcesso, integração e tela.
- Arquivos/commits: README.md §6, §11; branch docs/readme-entrega.
- Observações/lacunas: nenhuma.
- Revisão 2026-12-07: rebaixado de validado para implementado; comprovado por revisão do README; sem teste nomeado, comando e resultado próprios.

## [OBR-10.13] Matriz de testes no README

- Data: 2026-12-07
- Critérios comprovados: README §12.1 tem a matriz com objeto/método, requisito, caso (comum/fronteira/falha), resultado esperado, teste e lacuna conhecida para todos os objetos autorais, e justifica os casos que não se aplicam.
- Comando e resultado: revisão do README; os testes citados passam em `make test` (ETAPA 03).
- Arquivos/commits: README.md §12.1; branch docs/readme-entrega.
- Observações/lacunas: nenhuma.
- Revisão 2026-12-07: rebaixado de validado para implementado; comprovado por revisão do README; sem teste nomeado e resultado próprios.

## [OBR-10.14] Diagrama UML de classes

- Data: 2026-12-07
- Critérios comprovados: docs/UML.md (Mermaid) mostra as interfaces `PoliticaControle`, `Relogio` e `RepositorioHistorico`, as duas políticas, `ComandoAtuacao`/`GerenciadorComando` (Command) e os repositórios, coerentes com o código; é referenciado no README §9.
- Comando e resultado: revisão do diagrama contra os cabeçalhos e módulos.
- Arquivos/commits: docs/UML.md; branch docs/readme-entrega.
- Observações/lacunas: nenhuma.
- Revisão 2026-12-07: rebaixado de validado para implementado; comprovado por revisão do diagrama contra o código; sem teste nomeado, comando e resultado.

## [OBR-10.11] make cobertura gera relatórios C++ e Python

- Data: 2026-12-07
- Critérios comprovados: `make cobertura` (ETAPA 03) gerou build/relatorios/cpp/index.html e build/relatorios/python/index.html, com os testes passando; nenhum código autoral foi excluído (só `third_party/`, já previsto pelo starter).
- Comando e resultado: `make cobertura ETAPA=03` numa cópia do repositório em disco Linux: `Resumo: PASSOU`, C++ `lines: 96.7% (650 out of 672)`, `branches: 56.5%`; supervisor 98,9 % das instruções.
- Arquivos/commits: README.md §12.2; branch docs/readme-entrega.
- Observações/lacunas: em /mnt/c (WSL) dois testes originais da planta estouram 10 s sob instrumentação, mesmo sem alterações da equipe; documentado no README §12.2.

## [OBR-10.12] Lacuna de cobertura relevante explicada

- Data: 2026-12-07
- Critérios comprovados: README §12.2 analisa o laço contínuo do main.cpp (não executado nos testes; verificado manualmente), os ramos de exceção do ConversorJson e o significado das ramificações C++ geradas pelo compilador; a matriz aponta lacunas Python (`app.py` 66–68, `componentes.py` 112–113).
- Comando e resultado: revisão do relatório e do README.
- Arquivos/commits: README.md §12.1, §12.2; branch docs/readme-entrega.
- Observações/lacunas: nenhuma.
- Revisão 2026-12-07: rebaixado de validado para implementado; comprovado só por revisão do relatório e do README; sem teste nomeado, comando e resultado.

## [OBR-10.16] AI_LOG.md preenchido (ou registro de não uso)

- Data: 2026-12-07
- Critérios comprovados: AI_LOG.md tem uma entrada por funcionalidade, com data, ferramenta, pedido, aceito, rejeitado, justificativa e validação.
- Comando e resultado: revisão do AI_LOG.md.
- Arquivos/commits: AI_LOG.md; branch docs/readme-entrega.
- Observações/lacunas: cada integrante deve revisar e completar com o próprio uso.
- Revisão 2026-12-07: rebaixado de validado para implementado; comprovado só por revisão do AI_LOG.md; sem teste nomeado, comando e resultado.

## [OBR-10.15] README final completo

- Data: 2026-12-07
- Critérios comprovados: os comandos do README (§2, §3 e §12) foram executados num clone limpo da branch `projeto/04-entrega` (commit 6ddf32b), em pasta temporária fora do repositório e com um `.venv` novo: `python3 -m venv .venv`, `.venv/bin/python -m pip install -r requirements-dev.txt`, `make test PYTHON=.venv/bin/python`, `make cobertura PYTHON=.venv/bin/python`, `make planta`, `./build/controlador --dados dados`, `POO_DADOS=dados make supervisor PYTHON=.venv/bin/python`, `make controlador`, `./build/controlador --ajuda` e `--politica ligadesliga`.
- Comando e resultado: `make test` -> `Resumo: PASSOU; 17 executaveis autorais C++ e 38 casos autorais Python` (57 testes); `make cobertura` -> `Resumo: PASSOU`, C++ `lines: 96.7% (650 out of 672)`, Python `TOTAL 98%`, os dois `index.html` gerados; três processos simultâneos: planta até `ciclo=14 ... ack=12`, controlador `[ok] ciclo 13 processado; comando 12 emitido`, Streamlit `/_stcore/health` -> `ok`; `make controlador` -> `[ok] ciclo 14 processado`; ciclo repetido -> `[repetido]`, código 0. Nenhum comando do README falhou; nenhuma correção de comando foi necessária.
- Arquivos/commits: README.md; branch projeto/04-entrega.
- Observações/lacunas: mantido como implementado: a cobertura de todos os tópicos exigidos foi conferida por revisão (sem teste nomeado) e a seção de divisão de trabalho depende da confirmação do docente sobre trabalho individual (OBR-10.17).

## [OBR-10.17] Histórico de contribuição dos dois integrantes

- Data: 2026-12-07
- Critérios comprovados: nenhum. O projeto tem um único integrante (João Vitor Gomes Paixão), registrado no README §14; o enunciado prevê duplas e contribuições dos dois integrantes.
- Comando e resultado: não se aplica.
- Arquivos/commits: README.md §14; branch projeto/04-entrega.
- Observações/lacunas: não validado. A exigência depende de confirmação do docente sobre o trabalho individual; a revisão cruzada também não pôde ser feita (não há colega).
