# Diagrama de classes

Diagramas em Mermaid (renderizados pelo GitHub). Mostram as classes da equipe,
a interface de política (Strategy), o comando (Command) e os repositórios
(Repository). Getters e construtores triviais foram omitidos.

## Controlador C++

```mermaid
classDiagram
    direction LR

    class ControladorProcesso {
        +executarCiclo() ResultadoCiclo
    }
    class LeitorPlanta {
        +ler() json
    }
    class ValidadorAquisicao {
        +validar(json) DadosPlanta
    }
    class RastreadorCiclo {
        +classificar(EstadoControlador, DadosPlanta) ClassificacaoCiclo
        +registrar(EstadoControlador&, DadosPlanta) ClassificacaoCiclo
    }
    class GerenciadorComando {
        -timeoutCiclos: int
        +avaliar(EstadoControlador&, DadosPlanta) optional~ComandoAtuacao~
        +podeEmitir(EstadoControlador, DadosPlanta) bool
        +emitir(EstadoControlador&, DadosPlanta, Atuadores) ComandoAtuacao
    }
    class AnalisadorAlarmes {
        +idadeSegundos(DadosPlanta) int64
        +diagnosticar(DadosPlanta) DiagnosticoAquisicao
        +analisar(DadosPlanta) vector~Alarme~
    }
    class PoliticaControle {
        <<interface>>
        +decidir(DadosPlanta) Atuadores*
        +nome() string*
    }
    class ControleLigaDesliga {
        +decidir(DadosPlanta) Atuadores
    }
    class ControleProporcional {
        +decidir(DadosPlanta) Atuadores
    }
    class Relogio {
        <<interface>>
        +agoraEpoch() int64*
    }
    class RelogioSistema
    class ArmazenamentoEstado {
        +carregar() EstadoControlador
        +salvar(EstadoControlador)
    }
    class PublicadorComando {
        +publicar(ComandoAtuacao)
    }
    class PublicadorTelemetria {
        +publicar(Telemetria)
    }
    class ConfiguracaoControle {
        +malhaNivel() ParametrosMalha
        +malhaTemperatura() ParametrosMalha
        +limitesAlarme() LimitesAlarme
        +obsoleta(int64) bool
    }
    class DadosPlanta {
        +sessao, ciclo, timestamp
        +leituraPorTipo(string) Leitura
    }
    class Leitura
    class Atuadores {
        +bomba, aquecedor em 0..100
    }
    class ComandoAtuacao {
        +id, sessao, cicloEmissao
        +estado: Pendente|Confirmado|Expirado
        +confirmar() bool
        +expirar() bool
    }
    class EstadoControlador {
        +sessao, ultimoCiclo
        +comando: optional~ComandoAtuacao~
        +reiniciarSessao(string)
    }
    class Telemetria
    class Alarme
    class ErroControlador {
        +categoria: Ausente|Invalida|Estado|Escrita
    }

    ControladorProcesso *-- LeitorPlanta
    ControladorProcesso *-- ValidadorAquisicao
    ControladorProcesso *-- RastreadorCiclo
    ControladorProcesso *-- GerenciadorComando
    ControladorProcesso *-- AnalisadorAlarmes
    ControladorProcesso *-- ArmazenamentoEstado
    ControladorProcesso *-- PublicadorComando
    ControladorProcesso *-- PublicadorTelemetria
    ControladorProcesso o-- PoliticaControle : Strategy (contexto)
    PoliticaControle <|.. ControleLigaDesliga
    PoliticaControle <|.. ControleProporcional
    AnalisadorAlarmes o-- Relogio
    Relogio <|.. RelogioSistema
    ControleLigaDesliga ..> ConfiguracaoControle
    ControleProporcional ..> ConfiguracaoControle
    AnalisadorAlarmes ..> ConfiguracaoControle
    ValidadorAquisicao ..> DadosPlanta : cria
    DadosPlanta *-- Leitura
    DadosPlanta *-- Atuadores
    GerenciadorComando ..> ComandoAtuacao : Command (emite/confirma/expira)
    ComandoAtuacao *-- Atuadores
    EstadoControlador o-- ComandoAtuacao
    ArmazenamentoEstado ..> EstadoControlador : Repository
    Telemetria *-- DadosPlanta
    Telemetria *-- Alarme
    Telemetria o-- ComandoAtuacao
    PublicadorTelemetria ..> Telemetria
    PublicadorComando ..> ComandoAtuacao
```

Funções livres (sem estado): `criarPolitica` (única que conhece as políticas
concretas), `escreverAtomicamente`, `conversor_json::*`, `tempo_utc::analisar`,
`analisarArgumentos`, `textoDiagnostico` e `diagnosticoDeFalha`.

## Supervisório Python

```mermaid
classDiagram
    direction LR

    class ServicoSupervisor {
        +atualizar() ResultadoSupervisor
        +consultar_historico(sessao) list
        +sessoes() list
    }
    class LeitorTelemetria {
        +ler() object
    }
    class ValidadorTelemetria {
        +validar(object) RegistroTelemetria
    }
    class DiagnosticoAquisicao {
        +avaliar(RegistroTelemetria) Diagnostico
        +de_falha(ErroSupervisor) Diagnostico
    }
    class RepositorioHistorico {
        <<abstract>>
        +registrar(RegistroTelemetria) bool*
        +consultar(sessao, limite) list*
        +sessoes() list*
    }
    class RepositorioHistoricoSqlite {
        UNIQUE(sessao, ciclo)
        +contar() int
    }
    class RepositorioHistoricoMemoria
    class ExportadorCsv {
        +linhas(registros) list
        +gerar(registros) str
    }
    class RegistroTelemetria {
        +sessao, ciclo, timestamp
        +leitura(tipo) LeituraTelemetria
        +para_documento() dict
    }
    class ConfiguracaoSupervisor {
        +do_ambiente() ConfiguracaoSupervisor
    }
    class componentes {
        <<módulo>>
        +mostrar_*()
    }

    ServicoSupervisor o-- LeitorTelemetria
    ServicoSupervisor o-- ValidadorTelemetria
    ServicoSupervisor o-- DiagnosticoAquisicao
    ServicoSupervisor o-- RepositorioHistorico : Repository
    RepositorioHistorico <|-- RepositorioHistoricoSqlite
    RepositorioHistorico <|-- RepositorioHistoricoMemoria
    RepositorioHistoricoSqlite ..> ValidadorTelemetria : relê documento
    ValidadorTelemetria ..> RegistroTelemetria : cria
    ExportadorCsv ..> RegistroTelemetria
    componentes ..> RegistroTelemetria
```

`app.py` monta as dependências a partir de `ConfiguracaoSupervisor` e chama
`ServicoSupervisor.atualizar()` a cada 2 s; `componentes` só desenha.
