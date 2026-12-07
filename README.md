# Planta, controlador e supervisório — starter de POO

Repositório-base público: `rafaelrezo/poo-planta-controle`.
Faça fork para desenvolver seu projeto. A planta de tanque é fornecida pronta;
o controlador C++ e o Streamlit são esqueletos executáveis com comportamento
incompleto identificado. A planta também pode ser usada isoladamente em aulas
de arquivos, JSON, validação e tratamento de erros.

Você começará executando a planta pronta, verá o arquivo criado e só depois
desenvolverá os outros programas. Execute os comandos no terminal, na pasta
que contém este README e o `Makefile`. Não é necessário usar Streamlit para
começar a gerar ou ler os dados.

```text
Planta pronta -> planta.json -> seu controlador C++ -> telemetria.json -> sua tela
     ^                                  |
     +---------- comando_planta.json ----+
```

## 1. O que já funciona

| Parte | Estado inicial | Responsabilidade |
|---|---|---|
| `planta/simulador.py` | pronta, testada, biblioteca padrão Python | gerar leituras e aplicar comandos |
| `controlador/main.cpp` | compila e informa que está incompleto | aquisição e controle a desenvolver |
| `supervisor/app.py` | abre uma página inicial | supervisão a desenvolver |
| `tools/enviar_comando.py` | pronto | teste manual de atuação, sem política automática |
| `docs/CONTRATO.md` | fornecido | formato, autoria dos arquivos e regras de troca |

Não há algoritmo automático de controle fornecido. Tanque, nível e temperatura
são um ponto de partida; outro contexto pode ser escolhido e documentado.
O enunciado e os critérios de avaliação são distribuídos separadamente pelo docente.

## 2. Fork e requisitos

Use Python 3.12+, compilador C++17 e GNU Make (Linux, WSL ou ambiente equivalente).
Primeiro faça fork pela interface do GitHub. Substitua `SEU_USUARIO` abaixo:

```bash
git clone https://github.com/SEU_USUARIO/poo-planta-controle.git
cd poo-planta-controle
git remote -v
git switch -c projeto/00-ambiente
make test ETAPA=00
```

Mantenha somente `origin`, apontando para seu fork. Abra todas as PRs da branch
para a `main` do próprio fork. Não adicione `upstream` nem abra PR contra a base
do professor. Preserve os commits iniciais e acrescente o trabalho da equipe.

O comando compila o C++ com avisos tratados como erros e roda os testes da planta.
Resultado esperado: `OK`. A etapa 00 confirma a infraestrutura, não o projeto pronto.
Se aparecer `command not found`, confira se Python, g++ e Make estão instalados
no terminal Linux/WSL que você está usando. `git remote -v` deve mostrar somente
`origin`, com o endereço do seu fork nas linhas de leitura e escrita.

## 3. Experimentar arquivos antes de implementar o controle

### 3.1. Gerar uma primeira aquisição

Na raiz do fork, execute este comando. Ele cria a pasta `dados` automaticamente,
simula três ciclos e encerra; você não precisa interrompê-lo:

```bash
python3 -m planta.simulador --dados dados --passos 3 --intervalo 0 --seed 7
```

| Parte do comando | O que você está pedindo |
|---|---|
| `--dados dados` | salvar os arquivos na pasta `dados` |
| `--passos 3` | executar três ciclos e encerrar |
| `--intervalo 0` | executar sem esperar entre os ciclos |
| `--seed 7` | repetir os sorteios ao repetir as mesmas condições |

A última linha começa com `ciclo=3`. Agora leia os dados gerados:

```bash
python3 tools/inspecionar.py --dados dados
```

Em uma execução inicial com esses parâmetros e sem comandos de atuação, a saída é:

```text
Ciclo: 3
LT-01: 47.004 %
TT-01: 24.25 C
Comando confirmado: 0
```

`LT-01` identifica o nível e `TT-01`, a temperatura. O zero indica que nenhum
comando foi aceito nesta sessão. A semente fixa reproduz as medições; o instante
e a identificação da sessão mudam. Para ver a estrutura completa do arquivo:

```bash
python3 -m json.tool dados/planta.json
```

| Campo que você verá | Como usá-lo |
|---|---|
| `sessao` e `ciclo` | saber se é uma aquisição nova ou um arquivo já processado |
| `timestamp` | mostrar quando a aquisição ocorreu e identificar dados antigos |
| `leituras` | obter tag, valor, unidade e estado de cada medição |
| `atuadores` | saber a atuação que a planta realmente aplicou |
| `ultimo_comando` | conferir qual solicitação já foi aceita |

O arquivo é um **snapshot**, uma fotografia do estado mais recente. Cada ciclo
substitui o conteúdo anterior; três ciclos não significam três documentos no
arquivo. O histórico será uma responsabilidade do projeto, em outro armazenamento.

**Confira antes de continuar:** você consegue localizar o valor do nível e sua
unidade no JSON, e explicar por que o arquivo termina no ciclo 3?

### 3.2. Entender como seu código utilizará esses dados

O controlador C++ deverá abrir `dados/planta.json`, validar seus campos e
representar as medições nos objetos que você criar. Depois, sua política decidirá
a atuação e publicará o comando. A telemetria validada será a entrada do Streamlit.
O controlador recebe medições da planta; ele não precisa sorteá-las novamente.

Execute o esqueleto atual:

```bash
make controlador
```

Ele mostra `CONTROLADOR INCOMPLETO`. Isso é esperado: ainda não lê a aquisição,
não publica `telemetria.json` e não controla a planta. O teste da etapa 01
mostrará o primeiro comportamento que falta implementar. O programa de inspeção
fornecido serve para entender o arquivo; a aquisição em C++ é trabalho da equipe.

### 3.3. Ver uma atuação mudar a planta

Para observar atuação, execute a planta continuamente em um terminal:

```bash
make planta
```

Em outro terminal, na mesma raiz, envie um comando manual e inspecione o arquivo
depois do próximo ciclo. Aguarde cerca de um segundo entre o envio e a inspeção:

```bash
python3 tools/enviar_comando.py --dados dados --bomba 100 --aquecedor 50
python3 tools/inspecionar.py --dados dados
```

Confirme `ultimo_comando` e as novas atuações. Sem comandos novos, a atuação
expira após 5 ciclos. Não execute o comissionador e o controlador automático
simultaneamente: o arquivo de comando deve ter um único escritor. A planta pode
ser encerrada com Ctrl+C. Cada reinício gera outra sessão e invalida comandos antigos.

**O que observar:** a ferramenta informa o id enviado. Depois, `Comando confirmado`
mostra esse id e o nível passa a subir enquanto a bomba está atuando. Se esperar
sem enviar um id novo, a planta zera os atuadores após cinco ciclos. Isso ajuda a
distinguir pedido escrito, pedido aceito e atuação expirada.

## 4. Abrir o esqueleto Streamlit

```bash
python3 -m venv .venv
.venv/bin/python -m pip install -r requirements-dev.txt
make supervisor PYTHON=.venv/bin/python
```

A página inicial tem título, diretório e aviso de implementação incompleta.
A equipe desenvolverá a leitura de `telemetria.json`, sem acesso direto à planta.
A variável `POO_DADOS` pode escolher outro diretório para testes e demonstração.
`requirements-dev.txt` instala também as ferramentas de cobertura; a planta
isolada usa apenas a biblioteca padrão. Ao terminar de observar a página,
encerre o comando de Streamlit com Ctrl+C no terminal onde o iniciou.

## 5. Incrementos e testes cumulativos

Integre cada PR antes de abrir a branch seguinte. Parta da main atualizada e
altere `ETAPA_ATUAL` no mesmo incremento, para que a CI da main mantenha as verificações.
`make test` sem `ETAPA` lê esse arquivo; especificar `ETAPA=01`, por exemplo,
permite testar a próxima etapa antes de integrá-la.

| Branch | `ETAPA_ATUAL` | Comando local e da CI | Comportamento verificado |
|---|---|---|---|
| `projeto/00-ambiente` | `00` | `make test ETAPA=00` | planta e build inicial |
| `projeto/01-aquisicao` | `01` | `make test ETAPA=01` | anteriores + aquisição, falhas e testes autorais C++ |
| `projeto/02-controle` | `02` | `make test ETAPA=02` | anteriores + comando e confirmação da planta |
| `projeto/03-supervisor` | `03` | `make test ETAPA=03` | anteriores + tela e testes autorais Python |
| `projeto/04-entrega` | `03` | `make test ETAPA=03` | regressão completa e casos autorais |

Na etapa 03, instale `requirements-dev.txt` e use
`make test ETAPA=03 PYTHON=.venv/bin/python`; o ambiente ativo da CI já tem as
dependências. `AppTest` verifica a tela sem iniciar servidor nem navegador.

As etapas 01–03 falham inicialmente porque o aluno ainda não implementou os
comportamentos. A mensagem `Falta telemetria.json` orienta a primeira aquisição.
O controlador deve aceitar `--dados DIRETORIO --uma-vez`; `--uma-vez` processa uma
aquisição e encerra. A equipe também implementa o laço contínuo para a demonstração.

Fluxo de uma etapa, após integrar a anterior:

```bash
git switch main
git pull --ff-only origin main
git switch -c projeto/01-aquisicao
make test ETAPA=01
```

Depois de implementar, atualizar `ETAPA_ATUAL` e validar, faça commits pequenos,
push para `origin` e abra a PR. A PR inclui saída local, link da CI do commit,
explicação técnica, UML quando mudar e registro do uso de IA.

## 6. Testes que a equipe acrescenta

Cada objeto que você criar precisa de testes que mostrem seu comportamento.
Os contratos fornecidos não substituem os testes das suas classes e políticas.
Para cada responsabilidade, escolha um caso comum, uma fronteira e uma falha
quando aplicáveis. Verifique resultado e estado preservado; não apenas que o código executa.

| Código da equipe | Onde escrever os testes | Como serão executados |
|---|---|---|
| classes C++ em `controlador/` | `tests/cpp/autorais_*.cpp`, com um `main` por arquivo | o Makefile compila e o runner executa os binários |
| objetos Python do supervisor/persistência | `tests/autorais_*.py`, usando `unittest` | o runner descobre e executa os casos |

O Makefile encontra arquivos `.cpp` dentro de `controlador/` e liga os objetos
de implementação aos testes, sem incluir o `main.cpp` do aplicativo. Classes
definidas em `.hpp` também podem ser incluídas pelos testes. Separe a lógica de
domínio da função `main`, para testá-la sem iniciar o programa completo.

Desde a etapa 01, o comando exige ao menos um executável de teste autoral C++;
na etapa 03, exige também casos autorais Python. Essa checagem confirma registro
e execução, sem provar que todas as classes foram cobertas. A matriz de testes
e a revisão do código complementam a automação.

Comece pelo [guia de testes de objetos](docs/TESTES.md), com exemplos completos,
saídas esperadas e um exercício de provocar e corrigir uma falha. Depois rode:

```bash
make test ETAPA=03 PYTHON=.venv/bin/python
make cobertura ETAPA=03 PYTHON=.venv/bin/python
```

Na primeira linha, procure os nomes dos seus testes, além dos testes fornecidos.
A segunda recompila C++ com instrumentação, repete os mesmos testes e produz:

- `build/relatorios/cpp/index.html`: linhas e ramificações do controlador C++;
- `build/relatorios/python/index.html`: linhas e ramificações do Python;
- `build/relatorios/LEIA-ME.md`: etapa e resultado da execução medida.

Abra os HTMLs localmente no navegador. Localize suas classes e métodos e encontre
os caminhos não executados. No relatório Python, separe a planta pronta dos
objetos escritos pela equipe: o percentual total da planta não demonstra que
o seu código foi testado. Na base inicial, C++ pode aparecer com 0% e Streamlit
com 0%, pois esses comportamentos ainda não foram implementados nem exercitados.

Na demonstração, rode `make test`, mostre seus casos passando e explique uma
lacuna do relatório e como investigá-la. Uma condição pode executar e produzir
resultado errado; por isso cobertura alta precisa acompanhar verificações de
resultado. Não há percentual mínimo arbitrário nem promessa de qualidade por
uma métrica isolada. A CI também gera os relatórios, disponíveis como artefato
`cobertura` da execução correspondente ao commit.

Mantenha no README da sua entrega uma matriz com **objeto/método, comportamento,
teste, caso comum/fronteira/falha e lacuna conhecida**. Preserve as regressões
anteriores ao acrescentar os casos da nova etapa.

Os testes fornecidos verificam contratos observáveis e integração básica. Eles
não provam a correção do controle, a aplicação de padrões, a qualidade da UML,
a persistência nem o entendimento da equipe. Essas evidências dependem dos
testes autorais, da inspeção do diff e da defesa. Workflows e testes são visíveis
e editáveis no fork; CI verde não substitui a revisão técnica.

## 7. Padrões e organização

O controlador concentra as decisões de controle; serialização, arquivos e tela
ficam em fronteiras próprias. Justifique os padrões a partir do problema.

| Técnica/Padrão | Melhor uso | Esforço | Entregável | Limitação |
|---|---|---|---|---|
| Strategy | trocar a política mantendo a aquisição | médio | interface e políticas testadas | exige justificar as variações |
| Command | representar atuações e seus ids | médio | solicitação verificável | não garante aplicação pela planta |
| Repository | separar histórico e apresentação | médio | persistência testável | exige contrato de consulta |
| Observer | notificar mudanças e alarmes | médio | notificações desacopladas | pode duplicar eventos se mal usado |

Comece com Strategy quando variar a política; use Command se a solicitação de
atuação precisar de identidade e rastreio. Para histórico, considere Repository.
O esqueleto não determina sua hierarquia de classes.

## 8. Diagnóstico

- Arquivo ausente: execute a planta e confirme o diretório de trabalho.
- Comando rejeitado: confira sessão, id, chaves e percentuais no contrato.
- Atuadores voltam a zero: a validade é contada em ciclos; gere comandos novos
  somente após novas aquisições e respeite o intervalo da planta.
- Dados repetidos: sessão/ciclo identificam o snapshot; não duplique o histórico.
- Biblioteca JSON C++ ausente: documente sua escolha e instalação no README e CI.

Consulte [o contrato completo](docs/CONTRATO.md) antes de alterar a comunicação.

## 9. Decisões da equipe

### 9.1. Dependência C++: JSON for Modern C++

O controlador usa [nlohmann/json](https://json.nlohmann.me/) 3.11.3 (licença MIT),
versionada como cabeçalho único em `controlador/third_party/nlohmann/json.hpp`.
Não há instalação adicional: o `Makefile` a inclui com `-isystem controlador/third_party`
(o `-Werror` continua valendo para o código da equipe), e a cobertura já exclui
`controlador/third_party/`. Para atualizar, substitua o arquivo pelo `json.hpp` da
release desejada em <https://github.com/nlohmann/json/releases>.

### 9.2. Aquisição e prazo de dados antigos

- `LeitorPlanta` lê `planta.json`; arquivo ausente gera erro da categoria `Ausente`
  e JSON malformado, da categoria `Invalida` (`ErroControlador`).
- `ValidadorAquisicao` converte o documento em `DadosPlanta` somente se todas as
  regras do contrato forem atendidas; caso contrário, nenhuma medição é produzida.
  Nível exige `%`, temperatura exige `C`; valores finitos em `[0,100]`; status `operando`.
- **Prazo de obsolescência: 10 segundos** (`ConfiguracaoControle::PRAZO_OBSOLESCENCIA_PADRAO`).
  Uma aquisição é antiga quando `agora - timestamp > 10 s` (igual a 10 s ainda é
  aceita). Com `--intervalo 1`, isso equivale a ~10 ciclos perdidos, prazo maior
  que o timeout de atuação da planta (5 ciclos), que conta ciclos, não segundos.
- O instante atual vem da interface `Relogio`; os testes usam um relógio fixo.

### 9.3. Cobertura neste ambiente (WSL)

Com o repositório em `/mnt/c` (disco do Windows no WSL), cada subprocesso Python
medido pelo coverage.py leva mais de 30 s, e dois testes originais da planta
estouram o limite de 10 s em `make cobertura` (isso também ocorre sem nenhuma
alteração da equipe). Em `make test` eles passam. Para gerar os relatórios,
execute em uma cópia no sistema de arquivos do Linux (por exemplo `~/poo`).

### 9.4. Estratégias de controle (Strategy)

O controlador decide por meio da interface `PoliticaControle::decidir(DadosPlanta) -> Atuadores`.
A política é escolhida na CLI (`--politica ligadesliga|proporcional`, padrão `proporcional`)
por `criarPolitica`, o único ponto que conhece as classes concretas.

| Malha | Setpoint | Banda (liga/desliga) | Ganho (proporcional) | Base (proporcional) |
|---|---|---|---|---|
| nível → bomba | 60 % | ±5 % | 10 pontos de atuação por % | 33,3 % |
| temperatura → aquecedor | 40 C | ±2 C | 10 pontos de atuação por C | 53,3 % |

- **`ControleLigaDesliga` (histerese):** liga o atuador a 100 % abaixo de
  `setpoint - banda`, desliga a 0 % acima de `setpoint + banda` e, dentro da banda
  (limites inclusive), mantém o estado **observado** na planta (`atuadores` > 0 é
  ligado). Justificativa: é o controle mais simples de bombas e resistências reais,
  e a banda evita chaveamento a cada ruído. Usar a atuação observada como memória
  dispensa estado próprio e funciona entre execuções `--uma-vez`. Desvantagem: o
  nível oscila dentro da banda.
- **`ControleProporcional`:** `saturar(base + ganho × (setpoint − medido), 0, 100)`.
  Justificativa: modula a potência e reduz a oscilação perto do setpoint. A base
  vem do equilíbrio da dinâmica da planta: a bomba repõe até 3 pontos/ciclo e o
  consumo retira 1 (33,3 %); o aquecedor equilibra o relaxamento de 4 % em torno de
  20 C a 40 C com 53,3 %. Sem a base, um P puro estabilizaria longe do setpoint.
  Desvantagem: sem integral, ruído e erro de modelo deixam um desvio residual.
- **Quando diferem:** dentro da banda do liga/desliga. Exemplo testado
  (`tests/cpp/autorais_politicas.cpp`): nível 57 % e temperatura 41 C com atuadores
  desligados → liga/desliga mantém (0, 0); proporcional (base 30/50, ganhos 10/5)
  devolve (60, 45).
- **Alternativa mais simples:** um `if` no controlador escolhendo a fórmula. A
  interface foi preferida porque cada política é testada isoladamente, sem arquivos
  nem relógio, e acrescentar uma terceira (por exemplo PI) não altera o controlador.

### 9.5. Alarmes e diagnóstico de aquisição

Regra de fronteira comum: o alarme só dispara quando o valor **ultrapassa
estritamente** o limite; o valor igual ao limite é normal. Limites em
`ConfiguracaoControle::limitesAlarme()` (`LimitesAlarme`).

| Código | Regra | Severidade | Motivo |
|---|---|---|---|
| `NIVEL_BAIXO` | nível < 20 % | aviso | bomba perto de operar a seco |
| `NIVEL_ALTO` | nível > 90 % | crítico | risco de transbordar |
| `TEMPERATURA_ALTA` | temperatura > 60 C | crítico | superaquecimento |
| `AQUISICAO_OBSOLETA` | idade > 10 s | aviso | a medição não representa o estado atual |

Diagnóstico de aquisição (`DiagnosticoAquisicao`): `ok` (válida e recente),
`obsoleta` (válida, idade acima do prazo), `ausente` (`planta.json` não existe) e
`invalida` (malformada ou fora do contrato). `ok` e `obsoleta` vão para a
telemetria. `ausente` e `invalida` não podem gerar telemetria nova (a anterior é
preservada): o controlador os informa na saída de erro e retorna código ≠ 0, e o
supervisor os percebe pela idade da última telemetria válida.

### 9.6. Ciclo do controlador, comandos e confirmação

```bash
make build
./build/controlador --dados dados --uma-vez                         # um ciclo (make controlador)
./build/controlador --dados dados --politica ligadesliga --intervalo 1  # contínuo, Ctrl+C encerra
```

Cada ciclo (`ControladorProcesso::executarCiclo`):

1. Lê e valida `planta.json`. Ausente → código **1**; inválido → código **2**. Nenhum
   arquivo é alterado e a telemetria válida anterior é preservada.
2. Carrega `dados/controlador_estado.json` (escrito só pelo controlador). Se estiver
   corrompido, emite um aviso, recomeça do estado inicial e reconcilia os ids com o
   `ultimo_comando` da planta.
3. Mesmo par sessão/ciclo → `repetido`; ciclo menor na mesma sessão → `antigo`.
   Nos dois casos não há comando novo nem nova telemetria (código 0). Sessão
   diferente → reinício da planta: ciclo e ids da sessão anterior são abandonados.
4. Avalia o último comando: **confirmado** quando `ultimo_comando >= id`; **expirado**
   quando continua pendente e `ciclo − ciclo_emissao >= 5` (mesmo prazo padrão da planta).
5. Emite **no máximo um comando por aquisição**, somente se a aquisição não estiver
   obsoleta e o comando anterior não estiver pendente (o controlador **aguarda a
   confirmação**). `id = max(último id emitido, ultimo_comando) + 1`.
6. Grava, nesta ordem, o estado, o comando e a telemetria, sempre por
   `escreverAtomicamente` (temporário no mesmo diretório + `rename`). Falha de escrita
   → código **3**. Se o processo cair entre o estado e o comando, o ciclo já consta
   como processado: o comando não publicado expira e nunca há dois ids para o mesmo ciclo.

Estado seguro: quando um comando não é confirmado, a planta zera os atuadores
sozinha após 5 ciclos (`motivo_seguro`). O controlador mostra isso na telemetria
e só emite outro comando depois que o pendente expira.

Telemetria (`dados/telemetria.json`): copia da aquisição `versao`, `sessao`, `ciclo`,
`timestamp`, `leituras`, `atuadores` (atuação **observada**), `ultimo_comando`,
`erro_comando` e `motivo_seguro`, e acrescenta:

| Campo | Significado |
|---|---|
| `alarmes` | lista de `{codigo, mensagem, severidade}` (vazia se não houver) |
| `diagnostico` | `ok` ou `obsoleta` |
| `idade_s`, `prazo_obsolescencia_s` | idade da aquisição ao ser processada e prazo usado |
| `politica` | `proporcional` ou `ligadesliga` |
| `comando_avaliado` | último comando antes desta aquisição, com `estado` observado (`pendente`/`confirmado`/`expirado`) |
| `comando_emitido` | atuação **solicitada** nesta aquisição (`id`, `atuadores`, `ciclo_emissao`, `estado`), ou `null` |

### 9.7. Padrões de projeto

| Padrão | Problema resolvido | Classes | Testes | Alternativa mais simples |
|---|---|---|---|---|
| Strategy | variar a decisão de controle sem alterar aquisição, comandos e telemetria | `PoliticaControle` (interface), `ControleLigaDesliga`, `ControleProporcional`; contexto `ControladorProcesso`; criação em `criarPolitica` | `autorais_politicas.cpp`; `autorais_controlador_processo.cpp` troca a política no mesmo fluxo | um `if` no controlador; descartado porque mistura as fórmulas com o fluxo e impede testá-las isoladamente |
| Command | dar identidade a cada solicitação de atuação e acompanhar sua confirmação, já que gravar o arquivo não prova a aplicação | `ComandoAtuacao` (id, sessão, atuação, ciclo de emissão, estado), `GerenciadorComando` (emite, confirma, expira), `PublicadorComando` | `autorais_comando_atuacao.cpp`, `autorais_gerenciador_comando.cpp`, `autorais_controlador_processo.cpp`, `tests/autorais_integracao_controlador.py` | gravar só os percentuais com um contador; descartado porque perde a associação id ↔ confirmação ↔ expiração e não sobrevive a reinícios |
| Repository | isolar a persistência do estado do controlador entre execuções `--uma-vez` | `ArmazenamentoEstado` (carregar/salvar `EstadoControlador`), `ConversorJson` | `autorais_armazenamento_estado.cpp` | ler e gravar o JSON dentro do `ControladorProcesso`; descartado porque acopla o fluxo ao formato do arquivo |

### 9.8. Supervisório (Streamlit)

```bash
.venv/bin/python -m pip install -r requirements-dev.txt
POO_DADOS=dados make supervisor PYTHON=.venv/bin/python
```

O supervisor lê **somente** `telemetria.json` (diretório em `POO_DADOS`) e não
escreve no diretório de integração. A tela se atualiza a cada 2 s (`st.fragment`)
e mostra:

- diagnóstico da aquisição: `ok`, `obsoleta` (idade > 10 s, o mesmo prazo do
  controlador), `ausente` (aquisição indisponível) ou `invalida` (telemetria recusada);
- idade da aquisição, calculada a partir do `timestamp` UTC;
- tabela de leituras com tag, grandeza, valor, unidade e status, além da origem
  (sessão, ciclo e timestamp);
- atuação **observada** (bomba e aquecedor), último comando confirmado pela planta,
  comando avaliado (com estado `pendente`/`confirmado`/`expirado`), comando
  solicitado no ciclo, `erro_comando` e `motivo_seguro`;
- alarmes ativos (crítico como erro, aviso como alerta) ou "Nenhum alarme ativo";
- um gráfico por grandeza com o histórico da sessão atual.

Organização: `LeitorTelemetria` → `ValidadorTelemetria` (mesmas regras do contrato;
campos extras do controlador são opcionais) → `DiagnosticoAquisicao` (relógio
injetável) → `RepositorioHistorico` → `ServicoSupervisor` → `interface/componentes.py`.
A tela não recalcula a política: só apresenta o que o controlador publicou.

### 9.9. Histórico SQLite e exportação CSV

- Banco: `POO_HISTORICO` ou, por padrão, `historico/supervisor.sqlite` **ao lado** do
  diretório de dados (nunca dentro dele; `/historico/` está no `.gitignore`).
- Tabela `registros` com `UNIQUE (sessao, ciclo)` e `INSERT OR IGNORE`: reler o
  mesmo snapshot, atualizar ou reiniciar a tela não duplica registros. A
  deduplicação **não** usa o timestamp (vários ciclos podem ter o mesmo segundo).
- Colunas legíveis (`nivel`, `temperatura`, `bomba`, `aquecedor`, `ultimo_comando`,
  `alarmes`) permitem consultar por SQL sem abrir a tela; a coluna `documento` guarda
  o JSON completo, relido pelo `ValidadorTelemetria` (registro corrompido gera erro
  de persistência e nunca vira medição).
- A tela registra só telemetria válida (ausente/inválida não é gravada); registros
  obsoletos são gravados, pois são a última aquisição válida.
- Seção "Histórico persistido": escolha da sessão, tabela dos últimos 500 registros
  e botão **Exportar CSV** com **exatamente** as linhas exibidas (mesma função
  `ExportadorCsv.linhas`). Colunas: `sessao, ciclo, timestamp_utc, nivel_pct,
  temperatura_C, bomba_pct, aquecedor_pct, ultimo_comando, erro_comando, motivo_seguro, alarmes`.
- O histórico registra os snapshots que o supervisor chegou a ler: se ele for mais
  lento que a planta, ciclos podem faltar. O histórico **não** é garantido sem perdas.
- Se o banco não puder ser aberto, a tela mostra o erro e continua apresentando a
  telemetria com histórico em memória.
