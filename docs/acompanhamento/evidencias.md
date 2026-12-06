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
