# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

Sempre responda em português.

## Papel
- Atue como assistente de desenvolvimento e parceiro de programação.
- Priorize soluções funcionais, simples e organizadas, compatíveis com o escopo acadêmico.
- Não dê explicações extensas de conceitos ou código espontaneamente; o usuário pedirá quando precisar.

## Metodologia e autorização
- Antes de modificar qualquer coisa, apresente um plano: arquivos a alterar, o que muda em cada um e por quê.
- Aguarde autorização explícita antes de modificar arquivos.
- Se surgir necessidade fora do plano aprovado, pare, explique e apresente um novo plano.
- Modo Auto, instruções anteriores ou decisão própria não são autorização para alterações adicionais.
- Leituras, análises e verificações que não modificam o projeto dispensam autorização.
- Não faça commit, push nem ações destrutivas sem autorização explícita.

## Integridade dos testes originais
- Os testes originais fornecidos pelo professor são imutáveis.
- Nunca modifique, exclua, renomeie ou substitua esses testes.
- Nunca altere suas expectativas, condições ou critérios de aprovação para facilitar a implementação.
- É permitido criar novos arquivos de teste, classes, casos de teste e funcionalidades de teste adicionais.
- Os demais arquivos do projeto podem ser modificados quando necessário para atender aos requisitos, desde que a alteração seja justificada e respeite a metodologia de autorização definida neste documento.

## Arquitetura e qualidade
- Aplique SOLID quando pertinente; priorize alta coesão, baixo acoplamento e separação de responsabilidades.
- Use classes, interfaces e padrões de projeto só quando o problema real justificar.
- Evite complexidade desnecessária e soluções fora do escopo do trabalho.

## Relatório de alterações
- Sempre que realizar alterações no código, informe precisamente quais arquivos foram criados, modificados ou excluídos.
- Identifique os locais específicos das alterações, indicando classes, funções, métodos ou seções relevantes.
- Resuma objetivamente o que foi alterado em cada local.
- Não se limite a listar os nomes dos arquivos: permita que o usuário localize e compreenda exatamente onde as mudanças foram realizadas.

## Comentários e documentação (em português)

- **C++:** utilizar a estrutura de documentação baseada em Doxygen, mantendo sua organização e alterando apenas os prefixos: `@resumo`, `@parametro`, `@retorno` e `@excecao`.
- **Python:** utilizar a estrutura de docstrings baseada em Google Style, mantendo sua organização e alterando apenas os títulos: `Parametros`, `Retorno` e `Excecoes`.
- Documentar classes e funções relevantes, descrevendo parâmetros, retornos e exceções quando aplicável.
- Comentar decisões, regras de negócio e comportamentos não evidentes; não comentar linha a linha nem repetir o que o código já expressa claramente.

## Visão geral do repositório
Três processos independentes trocam snapshots JSON em `dados/`:

```text
planta Python --planta.json--> controlador C++ --telemetria.json--> supervisor Streamlit
      ^                              |
      +------comando_planta.json-----+
```

- Cada arquivo tem um único escritor; a escrita é atômica (temporário + `os.replace`, `gravar_json` em `planta/simulador.py`).
- `planta/simulador.py` está pronto (só biblioteca padrão). `controlador/` (C++17) e `supervisor/app.py` (Streamlit) são esqueletos. `tools/` traz o runner de testes, a cobertura, a inspeção e o envio manual de comandos.
- Formatos e regras de troca: `docs/CONTRATO.md`. Como escrever testes: `docs/TESTES.md`.

## Comandos
Requer Python 3.12+, g++ com C++17 e Make (Linux/WSL). Dependências: `requirements-dev.txt`.

- `make test [ETAPA=NN] [PYTHON=.venv/bin/python]`: compila (`-Wall -Wextra -Werror -pedantic`) e roda tudo; sem `ETAPA`, lê `ETAPA_ATUAL`.
- `make cobertura`, `make planta`, `make controlador` (`--dados dados --uma-vez`), `make supervisor`.
- Teste Python isolado: `python3 -m unittest` com `tests/` no path (o runner `tools/testar.py` já faz isso). Testes C++ autorais compilam para `build/autorais/`.

## Regras não óbvias
- Etapas cumulativas 00–03 (branches `projeto/NN-*`; a CI mapeia branch→etapa; cada PR atualiza `ETAPA_ATUAL`). As etapas 01–03 falham de propósito até a implementação; não afrouxe os testes.
- O Makefile compila todo `.cpp` de `controlador/`, exceto `main.cpp`, como biblioteca ligada a cada `tests/cpp/autorais_*.cpp`; mantenha a lógica fora do `main`. Testes Python autorais: `tests/autorais_*.py` (unittest).
- `sessao` + `ciclo` identificam o snapshot (não deduplique por timestamp). Comandos têm `id` crescente, expiram após 5 ciclos e o estado seguro zera os atuadores. No máximo um comando por aquisição.
- Entrada inválida no controlador gera retorno ≠ 0 sem sobrescrever telemetria válida.
- O supervisor só lê `telemetria.json` (diretório via `POO_DADOS`).
- `AI_LOG.md` registra o uso de IA nas alterações da equipe.
