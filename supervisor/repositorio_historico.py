"""Interface do repositório de histórico (padrão Repository).

RepositorioHistorico define o contrato de persistência: registrar um
RegistroTelemetria sem duplicar a identidade (sessão, ciclo), consultar
registros e listar sessões. Isola a persistência da tela e permite testar o
histórico sem Streamlit. Não implementa armazenamento específico.

RepositorioHistoricoMemoria é uma implementação em memória, útil em testes
e como referência do comportamento esperado.
"""

from abc import ABC, abstractmethod


class RepositorioHistorico(ABC):
    """Contrato de persistência do histórico."""

    @abstractmethod
    def registrar(self, registro):
        """Registra um snapshot, ignorando (sessao, ciclo) já existentes.

        Parametros:
            registro: RegistroTelemetria validado.

        Retorno:
            True se inseriu; False se a identidade já existia.
        """

    @abstractmethod
    def consultar(self, sessao=None, limite=None):
        """Consulta registros em ordem de inserção (ciclo crescente na sessão).

        Parametros:
            sessao: filtra por sessão (None = todas).
            limite: devolve só os últimos N registros (None = todos).

        Retorno:
            Lista de RegistroTelemetria.
        """

    @abstractmethod
    def sessoes(self):
        """Retorno:
            Sessões registradas, na ordem do primeiro registro.
        """


class RepositorioHistoricoMemoria(RepositorioHistorico):
    """Histórico em memória (perdido ao encerrar o processo)."""

    def __init__(self):
        self._registros = {}

    def registrar(self, registro):
        chave = (registro.sessao, registro.ciclo)
        if chave in self._registros:
            return False
        self._registros[chave] = registro
        return True

    def consultar(self, sessao=None, limite=None):
        registros = [r for r in self._registros.values() if sessao is None or r.sessao == sessao]
        return registros if limite is None else registros[-limite:] if limite > 0 else []

    def sessoes(self):
        return list(dict.fromkeys(r.sessao for r in self._registros.values()))
