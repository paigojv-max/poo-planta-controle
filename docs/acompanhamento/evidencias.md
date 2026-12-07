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
- Critérios comprovados: a seção "9.4. Estratégias de controle (Strategy)" do README explica a motivação de cada política, a origem dos parâmetros (equilíbrio da dinâmica), quando as decisões diferem (dentro da banda), as desvantagens e a alternativa mais simples.
- Comando e resultado: revisão do README; o exemplo citado é verificado por `tests/cpp/autorais_politicas.cpp` (`make test ETAPA=00` PASSOU).
- Arquivos/commits: README.md §9.4; branch feat/controlador-politicas.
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
- Critérios comprovados: regra `nível < 20 %` → `NIVEL_BAIXO` (aviso), documentada no README §9.5. Teste abaixo (19,99 → alarma), no limite (20,0 → não alarma) e acima (20,01 → não alarma).
- Comando e resultado: `make test ETAPA=00` -> `OK: Alarme, AnalisadorAlarmes e DiagnosticoAquisicao, regras e fronteiras`.
- Arquivos/commits: controlador/src/monitoramento/AnalisadorAlarmes.cpp, tests/cpp/autorais_alarmes.cpp; branch feat/controlador-alarmes.
- Observações/lacunas: a presença do alarme em telemetria.json é verificada em feat/controlador-escrita. Há ainda `NIVEL_ALTO` (> 90 %), testado da mesma forma.

## [OBR-07.2] Alarme 2 com regra e fronteira explícitas

- Data: 2026-12-06
- Critérios comprovados: regra `temperatura > 60 C` → `TEMPERATURA_ALTA` (crítico), documentada no README §9.5. Teste abaixo (59,99 → não alarma), no limite (60,0 → não alarma) e acima (60,01 → alarma).
- Comando e resultado: `make test ETAPA=00` -> `OK: Alarme, AnalisadorAlarmes e DiagnosticoAquisicao, regras e fronteiras`.
- Arquivos/commits: controlador/src/monitoramento/AnalisadorAlarmes.cpp, tests/cpp/autorais_alarmes.cpp; branch feat/controlador-alarmes.
- Observações/lacunas: a presença do alarme em telemetria.json é verificada em feat/controlador-escrita.
