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
