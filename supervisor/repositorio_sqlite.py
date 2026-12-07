"""Implementação SQLite do repositório de histórico.

RepositorioHistoricoSqlite cumpre RepositorioHistorico com restrição de
unicidade em (sessão, ciclo), de modo que atualizar a tela ou reler o mesmo
snapshot não duplique registros. Não deduplica por timestamp, pois vários
ciclos podem compartilhar o mesmo segundo. Não apresenta nem exporta dados.

Cada operação abre e fecha sua própria conexão: a tela do Streamlit roda em
threads diferentes e o arquivo continua consultável por outros processos.
Colunas legíveis (nível, temperatura, atuadores...) permitem consultas SQL
diretas; a coluna `documento` guarda o JSON completo, relido pelo
ValidadorTelemetria, para que um registro corrompido nunca vire medição.
"""

from contextlib import closing
from datetime import datetime, timezone
import json
from pathlib import Path
import sqlite3

from supervisor.erros import PERSISTENCIA, ErroSupervisor
from supervisor.repositorio_historico import RepositorioHistorico
from supervisor.validador_telemetria import ValidadorTelemetria

ESQUEMA = """
CREATE TABLE IF NOT EXISTS registros (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    sessao TEXT NOT NULL,
    ciclo INTEGER NOT NULL,
    timestamp TEXT NOT NULL,
    nivel REAL NOT NULL,
    temperatura REAL NOT NULL,
    bomba REAL NOT NULL,
    aquecedor REAL NOT NULL,
    ultimo_comando INTEGER NOT NULL,
    alarmes TEXT NOT NULL,
    documento TEXT NOT NULL,
    registrado_em TEXT NOT NULL,
    UNIQUE (sessao, ciclo)
)
"""


class RepositorioHistoricoSqlite(RepositorioHistorico):
    """Histórico persistido em SQLite.

    Parametros:
        caminho: arquivo do banco; o diretório é criado se faltar.

    Excecoes:
        ErroSupervisor: categoria "persistencia" se o banco não puder ser criado.
    """

    def __init__(self, caminho):
        self.caminho = Path(caminho)
        self._validador = ValidadorTelemetria()
        try:
            self.caminho.parent.mkdir(parents=True, exist_ok=True)
            self._executar(lambda conexao: conexao.execute(ESQUEMA))
        except OSError as erro:
            raise ErroSupervisor(f"não foi possível criar o histórico: {erro}", PERSISTENCIA) from erro

    def _executar(self, operacao):
        try:
            with closing(sqlite3.connect(self.caminho, timeout=5)) as conexao:
                with conexao:  # transação: commit ao sair, rollback em erro
                    return operacao(conexao)
        except sqlite3.Error as erro:
            raise ErroSupervisor(f"falha no histórico SQLite: {erro}", PERSISTENCIA) from erro

    def registrar(self, registro):
        linha = (registro.sessao, registro.ciclo, registro.timestamp, registro.leitura("nivel").valor,
                 registro.leitura("temperatura").valor, registro.bomba, registro.aquecedor,
                 registro.ultimo_comando, ",".join(a.codigo for a in registro.alarmes),
                 json.dumps(registro.para_documento(), ensure_ascii=False),
                 datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"))
        cursor = self._executar(lambda conexao: conexao.execute(
            "INSERT OR IGNORE INTO registros (sessao, ciclo, timestamp, nivel, temperatura, bomba, aquecedor, "
            "ultimo_comando, alarmes, documento, registrado_em) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)", linha))
        return cursor.rowcount == 1

    def consultar(self, sessao=None, limite=None):
        if limite is not None and limite <= 0:
            return []
        filtro, parametros = ("WHERE sessao = ?", [sessao]) if sessao is not None else ("", [])
        # Os últimos N por id, devolvidos em ordem crescente de inserção.
        sql = f"SELECT documento FROM (SELECT id, documento FROM registros {filtro} ORDER BY id DESC"
        if limite is not None:
            sql += " LIMIT ?"
            parametros.append(limite)
        sql += ") ORDER BY id"
        linhas = self._executar(lambda conexao: conexao.execute(sql, parametros).fetchall())
        try:
            return [self._validador.validar(json.loads(documento)) for (documento,) in linhas]
        except (ValueError, ErroSupervisor) as erro:
            raise ErroSupervisor(f"registro corrompido no histórico: {erro}", PERSISTENCIA) from erro

    def sessoes(self):
        linhas = self._executar(lambda conexao: conexao.execute(
            "SELECT sessao FROM registros GROUP BY sessao ORDER BY MIN(id)").fetchall())
        return [sessao for (sessao,) in linhas]

    def contar(self):
        """Retorno:
            Quantidade total de registros (útil para verificar deduplicação).
        """
        return self._executar(lambda conexao: conexao.execute("SELECT COUNT(*) FROM registros").fetchone()[0])
