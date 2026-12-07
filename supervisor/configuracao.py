"""Parâmetros locais do supervisório.

ConfiguracaoSupervisor reúne o diretório de integração (variável POO_DADOS),
o caminho do banco SQLite (POO_HISTORICO), o prazo de obsolescência da
aquisição e o intervalo de atualização da tela. Apenas armazena e fornece
esses valores; não lê arquivos nem aplica regras de apresentação.
"""

from dataclasses import dataclass
import math
import os
from pathlib import Path

from supervisor.erros import ErroSupervisor

# Mesmo prazo do controlador (README §9.2): acima de 10 s a aquisição é antiga.
PRAZO_OBSOLESCENCIA_PADRAO_S = 10


@dataclass(frozen=True)
class ConfiguracaoSupervisor:
    """Parâmetros do supervisório.

    Parametros:
        diretorio_dados: diretório com telemetria.json (somente leitura).
        caminho_banco: arquivo SQLite do histórico, fora de diretorio_dados.
        prazo_obsolescencia_s: idade máxima, em segundos, de uma aquisição atual.
        intervalo_atualizacao_s: período da atualização automática da tela.

    Excecoes:
        ErroSupervisor: prazo ou intervalo não positivos ou não finitos.
    """

    diretorio_dados: Path
    caminho_banco: Path
    prazo_obsolescencia_s: float = PRAZO_OBSOLESCENCIA_PADRAO_S
    intervalo_atualizacao_s: float = 2.0

    def __post_init__(self):
        for nome in ("prazo_obsolescencia_s", "intervalo_atualizacao_s"):
            valor = getattr(self, nome)
            if isinstance(valor, bool) or not isinstance(valor, (int, float)) \
                    or not math.isfinite(valor) or valor <= 0:
                raise ErroSupervisor(f"{nome} deve ser número positivo")

    @property
    def caminho_telemetria(self):
        """Retorno:
            Caminho de telemetria.json dentro do diretório de integração.
        """
        return self.diretorio_dados / "telemetria.json"

    @classmethod
    def do_ambiente(cls, ambiente=None):
        """Cria a configuração a partir de variáveis de ambiente.

        Parametros:
            ambiente: mapeamento de variáveis (padrão: os.environ). Usa POO_DADOS
                (padrão "dados") e POO_HISTORICO (padrão: "historico/supervisor.sqlite"
                ao lado do diretório de dados, nunca dentro dele).

        Retorno:
            ConfiguracaoSupervisor com os demais valores padrão.
        """
        ambiente = os.environ if ambiente is None else ambiente
        dados = Path(ambiente.get("POO_DADOS", "dados"))
        padrao = dados.parent / "historico" / "supervisor.sqlite"
        return cls(dados, Path(ambiente.get("POO_HISTORICO", padrao)))
