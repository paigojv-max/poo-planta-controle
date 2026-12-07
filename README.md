# Planta, controlador e supervisório

Projeto final de POO: três processos independentes trocam snapshots JSON locais.
A planta (Python, fornecida) simula, o **controlador C++** decide e o
**supervisório Streamlit** apresenta e registra o histórico.

```text
planta Python --planta.json--> controlador C++ --telemetria.json--> supervisório Streamlit
      ^                              |                                    |
      +------comando_planta.json-----+                        historico/supervisor.sqlite
```

| Documento | Conteúdo |
|---|---|
| [docs/CONTRATO.md](docs/CONTRATO.md) | contrato JSON fornecido (envelope, autoria dos arquivos, confirmação) |
| [docs/UML.md](docs/UML.md) | diagramas de classes do controlador e do supervisório |
| [docs/TESTES.md](docs/TESTES.md) | guia de testes fornecido |
| [docs/GUIA_INICIAL.md](docs/GUIA_INICIAL.md) | guia original do starter (exploração da planta, fork, etapas) |
| [AI_LOG.md](AI_LOG.md) | registro do uso de IA |
| [docs/acompanhamento/](docs/acompanhamento/) | checklist de requisitos e evidências |

## 1. Cenário

| Item | Definição |
|---|---|
| Problema | manter um tanque aquecido com nível e temperatura próximos de valores desejados, apesar do consumo, da perda de calor e do ruído |
| Grandezas | nível `LT-01` (tipo `nivel`, unidade `%`) e temperatura `TT-01` (tipo `temperatura`, unidade `C`), ambas em `[0,100]` |
| Atuadores | bomba de enchimento e aquecedor, em percentual `[0,100]` |
| Objetivo de controle | nível em **60 %** e temperatura em **40 C** |
| Estados | aquisição `ok`, `obsoleta`, `ausente` ou `invalida`; comando `pendente`, `confirmado` ou `expirado`; planta em estado seguro (`motivo_seguro`) |
| Alarmes | `NIVEL_BAIXO` (< 20 %), `NIVEL_ALTO` (> 90 %), `TEMPERATURA_ALTA` (> 60 C), `AQUISICAO_OBSOLETA` (> 10 s) |
| Limites da simulação | dinâmica didática, sem calibração: a bomba soma até 3 pontos/ciclo, o consumo retira 1; o aquecedor soma até 1,5 C/ciclo, com relaxamento de 4 % para 20 C; há ruído uniforme e saturação em `[0,100]` |

Usamos o cenário do tanque fornecido, sem adaptar a planta nem o envelope do contrato.

## 2. Dependências

| Ferramenta | Uso |
|---|---|
| Linux ou WSL, GNU Make | build e execução |
| `g++` com C++17 e `gcov` da mesma versão | controlador e cobertura C++ |
| Python 3.12+ | planta, supervisório e testes |
| `requirements-dev.txt` (Streamlit, pandas, coverage.py, gcovr) | supervisório, testes da etapa 03 e cobertura |
| [nlohmann/json](https://json.nlohmann.me/) 3.11.3 (MIT) | JSON no C++; **já incluída** em `controlador/third_party/nlohmann/json.hpp` |

A biblioteca JSON é versionada como cabeçalho único: não há instalação adicional.
O `Makefile` a inclui com `-isystem controlador/third_party`, para que o `-Werror`
continue valendo para o código da equipe; a cobertura exclui `third_party/`. Para
atualizar, substitua o arquivo pelo `json.hpp` de outra release.

Ambiente limpo:

```bash
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements-dev.txt
make test PYTHON=.venv/bin/python          # ETAPA_ATUAL=03
```

## 3. Compilar e executar os três processos

Cada processo roda em um terminal próprio, na raiz do repositório:

```bash
make planta                                                   # 1. planta (Ctrl+C encerra)
./build/controlador --dados dados                             # 2. controlador contínuo (make build antes)
POO_DADOS=dados make supervisor PYTHON=.venv/bin/python       # 3. tela em http://localhost:8501
```

| Comando | Efeito |
|---|---|
| `make build` | compila `build/controlador` e os testes C++ |
| `make controlador` | um único ciclo (`--dados dados --uma-vez`) |
| `./build/controlador --politica ligadesliga` | troca a política (padrão `proporcional`) |
| `./build/controlador --intervalo 0.5` | espera entre ciclos no modo contínuo (padrão 1 s) |
| `./build/controlador --ajuda` | uso da CLI |

Códigos de saída de `--uma-vez`: `0` ciclo processado (inclusive repetido ou
obsoleto), `1` `planta.json` ausente, `2` aquisição inválida, `3` falha de
escrita, `64` argumento inválido. No modo contínuo, os mesmos diagnósticos são
impressos a cada ciclo e o processo segue até Ctrl+C.

Não execute `tools/enviar_comando.py` junto com o controlador: `comando_planta.json`
tem um único escritor.

## 4. Parâmetros

| Parâmetro | Valor | Onde |
|---|---|---|
| setpoint / banda / ganho / base do nível | 60 % / ±5 % / 10 / 33,3 % | `ConfiguracaoControle::malhaNivel` |
| setpoint / banda / ganho / base da temperatura | 40 C / ±2 C / 10 / 53,3 % | `ConfiguracaoControle::malhaTemperatura` |
| limites de alarme | nível < 20 %, nível > 90 %, temperatura > 60 C | `ConfiguracaoControle::limitesAlarme` |
| prazo de obsolescência | 10 s (controlador e supervisório) | `ConfiguracaoControle`, `ConfiguracaoSupervisor` |
| expiração de comando sem confirmação | 5 ciclos (igual ao padrão da planta) | `GerenciadorComando::TIMEOUT_PADRAO` |
| atualização da tela | 2 s | `ConfiguracaoSupervisor.intervalo_atualizacao_s` |
| diretório de integração | `POO_DADOS` (padrão `dados`) | supervisório |
| banco do histórico | `POO_HISTORICO` (padrão `historico/supervisor.sqlite`, ao lado de `POO_DADOS`) | supervisório |

As bases do proporcional vêm do equilíbrio da dinâmica: 33,3 % de bomba repõe
o consumo de 1 ponto/ciclo; 53,3 % de aquecedor compensa o relaxamento a 40 C
(`1,5·a/100 = 0,04·(40−20)`).

## 5. Contrato e extensões

Arquivos e escritores (`docs/CONTRATO.md` §1): a planta escreve `planta.json`; o
controlador escreve `comando_planta.json`, `telemetria.json` e o próprio
`controlador_estado.json` (permitido pelo contrato §3); o supervisório **só lê**
`telemetria.json` e grava o histórico fora de `dados/`. Toda escrita do
controlador usa `escreverAtomicamente` (temporário no mesmo diretório + `rename`).

A telemetria copia da aquisição validada `versao`, `sessao`, `ciclo`, `timestamp`,
`leituras`, `atuadores` (atuação **observada**), `ultimo_comando`, `erro_comando`
e `motivo_seguro`, e acrescenta:

| Campo | Significado |
|---|---|
| `alarmes` | lista de `{codigo, mensagem, severidade}` (vazia se não houver) |
| `diagnostico` | `ok` ou `obsoleta` |
| `idade_s`, `prazo_obsolescencia_s` | idade da aquisição ao ser processada e prazo usado |
| `politica` | `proporcional` ou `ligadesliga` |
| `comando_avaliado` | último comando antes desta aquisição, com o `estado` observado |
| `comando_emitido` | atuação **solicitada** nesta aquisição (`id`, `atuadores`, `ciclo_emissao`, `estado`), ou `null` |

Validação da aquisição (C++) e da telemetria (Python): `versao` inteiro 1 (não
booleano); `sessao` não vazia; `ciclo` inteiro > 0; `timestamp` UTC
`AAAA-MM-DDTHH:MM:SSZ` com data válida; exatamente uma leitura `nivel` em `%` e uma
`temperatura` em `C`, com valor finito em `[0,100]` e status `operando`; atuadores
`bomba` e `aquecedor` em `[0,100]`, sem chaves extras. `motivo_seguro` aceita os
valores do contrato e também `sem_comando` (valor inicial do simulador fornecido).
No supervisório, os campos acrescentados pelo controlador são opcionais.

### 5.1. Alarmes e diagnóstico de aquisição

Regra de fronteira comum: o alarme só dispara quando o valor **ultrapassa
estritamente** o limite; o valor igual ao limite é normal.

| Código | Regra | Severidade | Motivo |
|---|---|---|---|
| `NIVEL_BAIXO` | nível < 20 % | aviso | bomba perto de operar a seco |
| `NIVEL_ALTO` | nível > 90 % | crítico | risco de transbordar |
| `TEMPERATURA_ALTA` | temperatura > 60 C | crítico | superaquecimento |
| `AQUISICAO_OBSOLETA` | idade > 10 s | aviso | a medição não representa o estado atual |

Diagnóstico de aquisição: `ok` (válida e recente), `obsoleta` (válida, idade acima
do prazo), `ausente` (aquisição indisponível: `planta.json` ou `telemetria.json`
não existe) e `invalida` (fora do contrato). `ok` e `obsoleta` vão para a
telemetria. `ausente` e `invalida` não podem gerar telemetria nova sem sobrescrever
a anterior com dados inventados: o controlador os informa na CLI (códigos 1 e 2) e
o supervisório os mostra na tela.

## 6. Dados antigos e recuperação da comunicação

- **Prazo: 10 s.** Uma aquisição é antiga quando `agora − timestamp > 10 s`; igual a
  10 s ainda é atual. Com `--intervalo 1`, isso equivale a cerca de 10 ciclos perdidos.
  O prazo é diferente da expiração de comando, que conta ciclos (5).
- **Controlador:** dados antigos geram telemetria com `diagnostico: obsoleta` e o
  alarme `AQUISICAO_OBSOLETA`, sem comando novo. Arquivo ausente ou inválido não
  altera nenhum arquivo (código 1/2), e o ciclo seguinte com arquivo válido retoma
  normalmente. Se a planta reinicia (nova sessão), ciclo e ids são reiniciados.
  Se `controlador_estado.json` estiver corrompido, o controlador avisa, recomeça e
  reconcilia o próximo id com o `ultimo_comando` da planta.
- **Planta:** sem comando válido por 5 ciclos, zera os atuadores. Quando o controlador
  volta, emite um id maior que o `ultimo_comando`, e a planta o aceita.
- **Supervisório:** se o controlador ou a planta param, `telemetria.json` continua
  legível, mas a idade cresce e a tela mostra **aquisição obsoleta**. Arquivo
  ausente mostra **aquisição indisponível**; arquivo inválido mostra **telemetria
  recusada**. Em todos os casos o histórico persistido continua visível e a tela
  se recupera sozinha na próxima atualização com dados válidos.
- **Sem histórico completo:** os arquivos guardam só o último snapshot. Se o
  controlador ou a tela forem mais lentos que a planta, ciclos são perdidos.

## 7. Estratégias de controle (Strategy)

O controlador decide por meio da interface `PoliticaControle::decidir(DadosPlanta) → Atuadores`.
A política é escolhida na CLI (`--politica`) por `criarPolitica`, o único ponto
que conhece as classes concretas.

- **`ControleLigaDesliga` (histerese).**
  - *Regra:* liga a 100 % abaixo de `setpoint − banda`, desliga a 0 % acima de
    `setpoint + banda` e, dentro da banda (limites inclusive), mantém o estado
    **observado** na planta (`atuadores > 0` é ligado).
  - *Por quê:* é o controle típico de bombas e resistências; a banda evita
    chaveamento a cada ruído. A atuação observada serve de memória, o que funciona
    entre execuções `--uma-vez` sem estado próprio.
  - *Desvantagem:* o nível oscila dentro da banda.
- **`ControleProporcional`.**
  - *Regra:* `saturar(base + ganho × (setpoint − medido), 0, 100)`.
  - *Por quê:* modula a potência e reduz a oscilação perto do setpoint. A base
    (equilíbrio da planta) evita que um P puro estabilize longe do setpoint.
  - *Desvantagem:* sem integral, ruído e erro de modelo deixam um pequeno desvio.
- **Quando diferem:** dentro da banda. Exemplo testado: nível 57 % e temperatura
  41 C, com atuadores desligados. O liga/desliga mantém (0, 0); o proporcional
  (base 30/50, ganhos 10/5) devolve (60, 45).

## 8. Comandos e confirmação

Ciclo do controlador (`ControladorProcesso::executarCiclo`):

1. Lê e valida `planta.json` (ausente → 1; inválido → 2; nenhum arquivo é alterado).
2. Carrega o estado persistido (`ArmazenamentoEstado`).
3. Mesmo par sessão/ciclo → `repetido`; ciclo menor na mesma sessão → `antigo`:
   não há comando nem telemetria nova. Sessão diferente → reinício da planta.
4. Avalia o último comando: **confirmado** se `ultimo_comando ≥ id`; **expirado** se
   continua pendente e `ciclo − ciclo_emissao ≥ 5`.
5. Emite **no máximo um comando por aquisição**, só se a aquisição for atual e o
   comando anterior não estiver pendente: o controlador **aguarda a confirmação**.
   `id = max(último emitido, ultimo_comando) + 1`.
6. Grava estado, comando e telemetria, nessa ordem e atomicamente. Se o processo
   cair entre o estado e o comando, o ciclo já consta como processado: o comando
   não publicado expira e nunca há dois ids para o mesmo ciclo.

## 9. Padrões de projeto

| Padrão | Problema resolvido | Classes | Testes | Alternativa mais simples |
|---|---|---|---|---|
| Strategy | variar a decisão sem alterar aquisição, comandos e telemetria | `PoliticaControle`, `ControleLigaDesliga`, `ControleProporcional`; contexto `ControladorProcesso`; criação em `criarPolitica` | `autorais_politicas.cpp`; `autorais_controlador_processo.cpp` troca a política no mesmo fluxo | um `if` no controlador: mistura as fórmulas com o fluxo e impede testá-las isoladamente |
| Command | dar identidade a cada solicitação e acompanhar sua confirmação (gravar o arquivo não prova a aplicação) | `ComandoAtuacao`, `GerenciadorComando`, `PublicadorComando` | `autorais_comando_atuacao.cpp`, `autorais_gerenciador_comando.cpp`, `autorais_integracao_controlador.py` | gravar só os percentuais com um contador: perde a associação id ↔ confirmação ↔ expiração |
| Repository | isolar a persistência (estado do controlador; histórico do supervisório) das regras e da tela | `ArmazenamentoEstado`; `RepositorioHistorico` → `RepositorioHistoricoSqlite` / `RepositorioHistoricoMemoria` | `autorais_armazenamento_estado.cpp`, `autorais_supervisor_historico.py`, `autorais_supervisor_servico.py` | SQL e JSON dentro do fluxo e da tela: acopla regras ao armazenamento e impede testar sem banco |

Diagrama de classes: [docs/UML.md](docs/UML.md).

## 10. Supervisório

A tela lê só `telemetria.json`, se atualiza a cada 2 s (`st.fragment`) e mostra:

- diagnóstico (`ok`, `obsoleta`, `ausente` = indisponível, `invalida`) e idade da aquisição;
- tabela de leituras com tag, grandeza, valor, unidade, status e origem (sessão, ciclo, timestamp);
- atuação observada, último comando confirmado, comando avaliado com estado, comando
  solicitado no ciclo, `erro_comando` e `motivo_seguro`;
- alarmes ativos (crítico como erro, aviso como alerta) ou "Nenhum alarme ativo";
- um gráfico por grandeza com o histórico da sessão;
- histórico persistido por sessão e o botão **Exportar CSV**.

Fluxo: `LeitorTelemetria` → `ValidadorTelemetria` → `DiagnosticoAquisicao` (relógio
injetável) → `RepositorioHistorico` → `ServicoSupervisor` → `interface/componentes.py`.
A tela não recalcula a política.

## 11. Persistência

- SQLite com `UNIQUE (sessao, ciclo)` e `INSERT OR IGNORE`: reler o mesmo snapshot,
  atualizar ou reiniciar a tela não duplica registros. Não se deduplica por timestamp.
- Colunas legíveis (`nivel`, `temperatura`, `bomba`, `aquecedor`, `ultimo_comando`,
  `alarmes`) e `documento` (JSON completo, relido pelo validador; registro
  corrompido vira erro, nunca medição). Uma conexão por operação.
- Só telemetria válida é gravada; obsoleta é gravada, pois é a última aquisição válida.
- CSV com exatamente as linhas exibidas (`ExportadorCsv.linhas`): `sessao, ciclo,
  timestamp_utc, nivel_pct, temperatura_C, bomba_pct, aquecedor_pct, ultimo_comando,
  erro_comando, motivo_seguro, alarmes`.
- Se o banco não abrir, a tela mostra o erro e usa histórico em memória.

Consulta direta: `sqlite3 historico/supervisor.sqlite "SELECT sessao, ciclo, nivel, temperatura FROM registros"`.

## 12. Testes

```bash
make test PYTHON=.venv/bin/python        # ETAPA_ATUAL=03: contratos 00–03 + autorais
make cobertura PYTHON=.venv/bin/python   # relatórios em build/relatorios/
```

Resultado local (ETAPA 03): `Resumo: PASSOU; 17 executaveis autorais C++ e 38 casos
autorais Python` (57 casos unittest no total, incluindo os 19 contratos fornecidos).
Cada executável C++ imprime `OK: <objeto e comportamento>`; os casos Python aparecem
com o nome do método. Apoio de teste (fora da medição): `tests/cpp/ajuda_teste.hpp`,
`dados_teste.hpp`, `relogio_teste.hpp`, `pasta_teste.hpp` e `tests/apoio_supervisor.py`.
Nenhum teste fornecido foi alterado.

### 12.1. Matriz de testes

Tipos: **C** comum, **F** fronteira, **X** falha.

| Objeto/método | Requisito | Caso | Resultado esperado | Teste | Lacuna conhecida |
|---|---|---|---|---|---|
| `LeitorPlanta::ler` | 4.6 ausente/JSON inválido | C: documento válido; F: `null`, `[]`; X: ausente, vazio, truncado, lixo após o JSON | conteúdo entregue sem interpretar; erro `Ausente`/`Invalida`; recupera após correção | `autorais_leitor_planta.cpp` | permissão negada não testada (equivale a ausente) |
| `ValidadorAquisicao::validar` | 4.5, 4.6 tipo/unidade | C: aquisição completa; F: 0 e 100, inteiros JSON, `sem_comando`; X: 19 mutações de envelope, 9 campos ausentes, 15 de leituras e 5 de atuadores | `DadosPlanta` correto ou `ErroControlador`, sem medição parcial | `autorais_validador_aquisicao.cpp` | — |
| `tempo_utc::analisar` | 4.6 dados antigos | C: época e data conhecida; F: 23:59:59, 29/02 bissexto, ano 2000; X: 13 formatos/datas inválidos | segundos exatos ou recusa | `autorais_tempo_utc.cpp` | segundo bissexto (60) recusado por decisão |
| `Atuadores`, `Leitura`, `DadosPlanta` | 4.2 | C: campos; F: 0 e 100; X: negativo, > 100, NaN, infinito, tipo inexistente | invariantes protegidas; estado preservado após recusa | `autorais_modelos_aquisicao.cpp` | — |
| `ConfiguracaoControle` | 4.3, 4.6, 4.7 | C: padrões documentados; F: idade = prazo, banda 0, extremos; X: prazo ≤ 0, malha e limites inválidos | aceita/recusa; valor anterior preservado | `autorais_configuracao.cpp`, `autorais_alarmes.cpp` | — |
| `ControleLigaDesliga::decidir` | 4.3 | C: abaixo liga, acima desliga; F: limites da banda mantêm o estado; atuação parcial conta como ligada; X: sem temperatura | 0 ou 100 conforme histerese | `autorais_politicas.cpp` | — |
| `ControleProporcional::decidir` | 4.3 | C: erro zero → base; F: saída exatamente 0 e 100, saturação; X: sem temperatura | `base + ganho·erro` saturado; independe da atuação observada | `autorais_politicas.cpp` | — |
| duas políticas, mesma entrada | 4.3 | C: nível 57, temperatura 41, desligado | (0,0) × (60,45) | `autorais_politicas.cpp` | — |
| `criarPolitica` | 4.4 Strategy | C: dois nomes; X: desconhecido, vazio | instância certa ou erro | `autorais_politicas.cpp`, `test_politica_invalida_na_cli` | — |
| `AnalisadorAlarmes::analisar` | 4.7 | C: normal sem alarme; F: 19,99/20/20,01, 89,99/90/90,01, 59,99/60/60,01; simultâneos; X: sem temperatura | só dispara acima/abaixo estrito do limite | `autorais_alarmes.cpp` | — |
| `AnalisadorAlarmes::diagnosticar` | 4.6, 4.7 | F: idade 10 (ok) e 11 (obsoleta); relógio adiantado | `Ok`/`Obsoleta` + `AQUISICAO_OBSOLETA` | `autorais_alarmes.cpp` | — |
| `diagnosticoDeFalha`, `textoDiagnostico` | 4.7 | C: cada categoria | `ausente`/`invalida` | `autorais_alarmes.cpp` | — |
| `Alarme` | 4.7 | C: campos; X: código/mensagem vazios, severidade desconhecida | invariantes | `autorais_alarmes.cpp` | — |
| `escreverAtomicamente` | 6 escrita | C: cria e substitui; F: conteúdo vazio; X: diretório inexistente, destino ocupado | sem temporário residual; destino anterior preservado | `autorais_escrita_atomica.cpp` | queda de energia (sem `fsync`) fora do escopo |
| `ComandoAtuacao` | 4.4 Command | C: pendente → confirmado/expirado; F: valores mínimos; X: sessão vazia, id/ciclo 0, texto desconhecido | transições só a partir de pendente | `autorais_comando_atuacao.cpp` | — |
| `GerenciadorComando` | 4.5, 8 comando | C: id 1, confirmação, id 2; F: 4 ciclos pendente, 5 expira, timeout 1; X: segundo comando no ciclo, sessão divergente | aguarda confirmação; ids nunca reutilizados; reconcilia com `ultimo_comando` | `autorais_gerenciador_comando.cpp` | — |
| `RastreadorCiclo`, `EstadoControlador` | 4.6 repetição/reinício | C: novo ciclo; F: salto de ciclos; X: repetido, antigo, estado inconsistente | classifica; nova sessão reinicia ciclo e comando | `autorais_rastreador_ciclo.cpp` | — |
| `ArmazenamentoEstado`, `conversor_json::estadoDeJson` | 8 recuperação | C: ida e volta com/sem comando; F: ausente = inicial; X: JSON truncado e 10 documentos inválidos | estado restaurado ou erro `Estado`; recupera ao regravar | `autorais_armazenamento_estado.cpp` | — |
| `PublicadorComando`, `PublicadorTelemetria`, `conversor_json` | 4.5 | C: formatos exatos; F: listas vazias e nulos; X: diretório inexistente | JSON do contrato; origem preservada | `autorais_publicadores.cpp` | ramos internos de exceção da biblioteca JSON |
| `analisarArgumentos` | 4.1 | C: padrões e todas as opções; F: intervalo 3600; X: 0, negativo, texto, `nan`, opção desconhecida, valor ausente | opções ou erro | `autorais_argumentos_cli.cpp` | — |
| `ControladorProcesso::executarCiclo` | 4.5, 4.6 | C: ciclo 1 → comando 1; X: ausente, JSON inválido, unidade trocada, falha de escrita; F: repetido, antigo, obsoleta, nova sessão, estado corrompido, expiração | códigos 0/1/2/3; telemetria/comando preservados em falha | `autorais_controlador_processo.cpp` | — |
| binário `build/controlador` | 4.1, 4.5, 8 | C: confirmação muda a leitura; 8 ciclos com ids crescentes; F: expiração com a planta real; X: arquivo inválido e recuperação, política inválida | integração com a planta real (semente 11) | `autorais_integracao_controlador.py` | laço contínuo do `main` só verificado manualmente |
| `ConfiguracaoSupervisor` | 4.8 | C: ambiente; F: banco ao lado de `POO_DADOS`; X: prazo/intervalo inválidos | valores ou erro | `autorais_supervisor_validacao.py` | — |
| `LeitorTelemetria` | 4.6 | C: JSON; F: `null`; X: ausente, vazio, NaN, Infinity, bytes não UTF-8 | conteúdo ou `ErroSupervisor` com categoria | `autorais_supervisor_validacao.py` | — |
| `ValidadorTelemetria` | 4.6, 4.8 | C: telemetria completa; F: extensões ausentes, 0/100; X: dezenas de mutações | `RegistroTelemetria` ou recusa | `autorais_supervisor_validacao.py` | — |
| `DiagnosticoAquisicao` | 4.7, 4.8 | F: idade 10 (ok), 10,5 e 11 (obsoleta), negativa; X: ausente, inválida | estado, idade e mensagem | `autorais_supervisor_servico.py` | — |
| `ServicoSupervisor` | 4.8, 4.9 | C: registra; F: atualizações repetidas, nova sessão, obsoleta; X: ausente, inválida, persistência falha | histórico preservado; não duplica | `autorais_supervisor_servico.py`, `autorais_supervisor_historico.py` | — |
| `RepositorioHistoricoMemoria` | 4.9 | C/F: deduplicação, filtros, limite 0 | mesma semântica do SQLite | `autorais_supervisor_servico.py` | — |
| `RepositorioHistoricoSqlite` | 4.9 | C: cria e consulta; F: mesmo ciclo em outra sessão, mesmo segundo, limite; X: documento corrompido, arquivo não SQLite, diretório inválido | um registro por sessão/ciclo; persiste entre instâncias | `autorais_supervisor_historico.py` | concorrência de duas telas não testada |
| `ExportadorCsv` | 4.9 | C: linhas consultadas; F: lista vazia; X: vírgula e aspas | CSV igual à tabela | `autorais_supervisor_historico.py` | — |
| `componentes` (`tabela_leituras`, `serie_grandeza`, `texto_comando`) | 4.8 | C: tabela e séries; F: histórico vazio, sem comando | dados prontos para exibição | `autorais_supervisor_servico.py` | `mostrar_graficos` sem histórico (linhas 112–113) não é desenhado em teste de tela |
| `app.py` (tela) | 4.8, 4.9, 10 | C: caminho completo planta → C++ → tela; alarme, obsoleta, estado seguro; reexecução e reinício; X: banco inválido | valores, alertas, 2 gráficos, histórico sem duplicar, nada escrito em `dados/` | `autorais_supervisor_tela.py`, `autorais_supervisor_historico.py` | erro de consulta do histórico na tela (`app.py` 66–68) não exercitado |

Casos que não se aplicam: `Leitura`, `Telemetria` e `RelogioSistema` não têm regra
própria (só armazenam ou leem o relógio) e, por isso, não têm caso de falha.
`RelogioSistema` é verificado apenas por plausibilidade e monotonicidade.

### 12.2. Cobertura e lacunas

`make cobertura` gera `build/relatorios/cpp/index.html` e `build/relatorios/python/index.html`.
Medição da etapa 03 (código autoral):

| Escopo | Linhas | Ramificações |
|---|---|---|
| controlador C++ (todos os arquivos autorais) | 96,7 % (650/672) | 56,5 % (982/1738) |
| supervisório Python (`supervisor/`) | 98,9 % (445/450 instruções) | 96 % (77/80) |

- **Lacuna relevante 1:** o laço contínuo do `main.cpp` (71 % das linhas) não é
  executado pelos testes, que usam `--uma-vez`; foi verificado manualmente com os
  três processos (12 ciclos, 11 comandos confirmados, nível convergindo para 60 %).
  Toda a lógica do ciclo está em `ControladorProcesso`, com cobertura de 98 %.
- **Lacuna relevante 2:** `ConversorJson.cpp` (87 % das linhas) tem ramos para
  exceções da biblioteca JSON com tipos inesperados, convertidos em erro de estado;
  os casos principais (tipo errado, campo ausente) são testados.
- **Ramificações C++:** boa parte dos ~43 % não executados são ramos de exceção que o
  compilador gera para alocações e templates (`std::string`, `nlohmann::json`), não
  `if` escritos pela equipe. Os `if` das regras (fronteiras e falhas) estão
  exercitados, como mostra a matriz.
- A planta fornecida não entra nessa análise.
- **WSL em `/mnt/c`:** com o repositório no disco do Windows, cada subprocesso Python
  instrumentado leva mais de 30 s, e dois testes **originais** da planta estouram o
  limite de 10 s em `make cobertura` (isso ocorre também sem nenhuma alteração da
  equipe). Execute a cobertura numa cópia no sistema de arquivos do Linux (ex.: `~/poo`)
  ou na CI; `make test` não é afetado.

## 13. Limitações

- Modelo didático, sem calibração física; o estado seguro (atuadores zerados) é o da planta simulada.
- O proporcional não tem ação integral: com ruído, o nível oscila alguns décimos em torno de 60 %.
- O controlador aguarda a confirmação: se a planta recusar um comando, o próximo
  só sai após 5 ciclos (expiração). Nesse intervalo a planta pode entrar em estado seguro.
- O histórico guarda só os snapshots lidos; não é um registro sem perdas.
- Escrita atômica sem `fsync`: não garante durabilidade em queda de energia.
- Comandos de operador pela tela e TCP não foram implementados (extensões opcionais).
- O `--uma-vez` depende do relógio do sistema: relógios da planta e do controlador
  muito diferentes afetam o diagnóstico de obsolescência.
- A CI só reconhece cinco nomes exatos de branch (`projeto/00-ambiente`,
  `projeto/01-aquisicao`, `projeto/02-controle`, `projeto/03-supervisor`,
  `projeto/04-entrega`) e `main`. A aquisição só cumpre o contrato da etapa 01
  junto com a escrita da telemetria, por isso não há branch `projeto/01-aquisicao`:
  a etapa 01 é coberta pela `projeto/02-controle` (ETAPA 02 é cumulativa).

## 14. Divisão de trabalho e contribuições

Integrante único: João Vitor Gomes Paixão — implementação, testes e documentação.

Fork de entrega: `paigojv-max/poo-planta-controle`. As funcionalidades foram
desenvolvidas em branches encadeadas, cada uma partindo da anterior:

| Branch | Etapa da CI | Conteúdo |
|---|---|---|
| `projeto/00-ambiente` | 00 | aquisição, políticas de controle e alarmes do controlador |
| `projeto/02-controle` | 02 | comandos, confirmação, telemetria e ciclo completo do controlador |
| `projeto/03-supervisor` | 03 | tela do supervisório, histórico SQLite e exportação CSV |
| `projeto/04-entrega` | 03 | README de entrega, UML e acompanhamento |

## 15. Uso de IA

Cada alteração feita com IA está registrada em [AI_LOG.md](AI_LOG.md): pedido,
decisões aceitas, alternativas rejeitadas com justificativa e validação (testes e
cobertura). Cada integrante deve conseguir explicar e modificar todo o código.
