"""Testes de RepositorioHistoricoSqlite, ExportadorCsv e da persistência pela tela."""

import csv
import io
import json
import os
from pathlib import Path
import sqlite3
import tempfile
import unittest
from unittest.mock import patch

from apoio_supervisor import relogio_fixo, telemetria
from supervisor.diagnostico_aquisicao import DiagnosticoAquisicao
from supervisor.erros import PERSISTENCIA, ErroSupervisor
from supervisor.exportador_csv import COLUNAS, ExportadorCsv
from supervisor.leitor_telemetria import LeitorTelemetria
from supervisor.repositorio_sqlite import RepositorioHistoricoSqlite
from supervisor.servico_supervisor import ServicoSupervisor
from supervisor.validador_telemetria import ValidadorTelemetria

APP = Path(__file__).resolve().parents[1] / "supervisor" / "app.py"


def registro(**alteracoes):
    return ValidadorTelemetria().validar(telemetria(**alteracoes))


class BaseTemporaria(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.pasta = Path(self.tmp.name)
        self.banco = self.pasta / "historico" / "h.sqlite"


class TestRepositorioHistoricoSqlite(BaseTemporaria):
    def test_cria_banco_e_deduplica_por_sessao_ciclo(self):
        repositorio = RepositorioHistoricoSqlite(self.banco)
        self.assertTrue(self.banco.exists(), "diretório e banco criados")
        self.assertTrue(repositorio.registrar(registro(ciclo=1)))
        # Mesma identidade, outro timestamp/valor: ignorado (não deduplica por timestamp, mas por sessão/ciclo).
        self.assertFalse(repositorio.registrar(registro(ciclo=1, timestamp="2026-10-21T18:00:09Z")))
        # Ciclos distintos no mesmo segundo são registros distintos.
        self.assertTrue(repositorio.registrar(registro(ciclo=2)))
        # Mesmo ciclo em outra sessão é outro registro.
        self.assertTrue(repositorio.registrar(registro(sessao="s2", ciclo=1)))
        self.assertEqual(repositorio.contar(), 3)
        self.assertEqual(repositorio.sessoes(), ["s1", "s2"])

    def test_consulta_preserva_conteudo_ordem_e_limite(self):
        repositorio = RepositorioHistoricoSqlite(self.banco)
        original = registro(ciclo=7)
        repositorio.registrar(original)
        for ciclo in (8, 9, 10):
            repositorio.registrar(registro(ciclo=ciclo))
        repositorio.registrar(registro(sessao="s2", ciclo=1))
        self.assertEqual(repositorio.consultar(sessao="s1")[0], original, "registro relido é idêntico")
        self.assertEqual([r.ciclo for r in repositorio.consultar(sessao="s1")], [7, 8, 9, 10])
        self.assertEqual([r.ciclo for r in repositorio.consultar(sessao="s1", limite=2)], [9, 10])
        self.assertEqual([(r.sessao, r.ciclo) for r in repositorio.consultar(limite=2)], [("s1", 10), ("s2", 1)])
        self.assertEqual(repositorio.consultar(limite=0), [])
        self.assertEqual(repositorio.consultar(sessao="inexistente"), [])

    def test_persiste_entre_instancias_e_consultavel_por_sql(self):
        RepositorioHistoricoSqlite(self.banco).registrar(registro(ciclo=3))
        reaberto = RepositorioHistoricoSqlite(self.banco)
        self.assertFalse(reaberto.registrar(registro(ciclo=3)), "reinício não duplica")
        self.assertEqual([r.ciclo for r in reaberto.consultar()], [3])
        with sqlite3.connect(self.banco) as conexao:
            linha = conexao.execute("SELECT sessao, ciclo, nivel, temperatura, alarmes FROM registros").fetchone()
        self.assertEqual(linha, ("s1", 3, 48.5, 26.2, "NIVEL_BAIXO"))

    def test_registro_corrompido_e_banco_invalido(self):
        repositorio = RepositorioHistoricoSqlite(self.banco)
        repositorio.registrar(registro(ciclo=1))
        with sqlite3.connect(self.banco) as conexao:
            conexao.execute("UPDATE registros SET documento = ?", (json.dumps({"versao": 1}),))
        with self.assertRaises(ErroSupervisor) as contexto:
            repositorio.consultar()
        self.assertEqual(contexto.exception.categoria, PERSISTENCIA)
        lixo = self.pasta / "lixo.sqlite"
        lixo.write_text("isto não é um banco", encoding="utf-8")
        with self.assertRaises(ErroSupervisor):
            RepositorioHistoricoSqlite(lixo)
        (self.pasta / "arquivo").write_text("x", encoding="utf-8")
        with self.assertRaises(ErroSupervisor):
            RepositorioHistoricoSqlite(self.pasta / "arquivo" / "h.sqlite")


class TestExportadorCsv(unittest.TestCase):
    def test_csv_tem_exatamente_os_registros_consultados(self):
        registros = [registro(ciclo=1), registro(ciclo=2, erro_comando="id antigo", alarmes=[])]
        texto = ExportadorCsv().gerar(registros)
        linhas = list(csv.DictReader(io.StringIO(texto)))
        self.assertEqual(texto.splitlines()[0].split(","), COLUNAS)
        self.assertIn("nivel_pct", COLUNAS)
        self.assertIn("temperatura_C", COLUNAS)
        self.assertEqual([l["ciclo"] for l in linhas], ["1", "2"])
        self.assertEqual(linhas[0]["nivel_pct"], "48.5")
        self.assertEqual(linhas[0]["alarmes"], "NIVEL_BAIXO")
        self.assertEqual((linhas[1]["erro_comando"], linhas[1]["alarmes"], linhas[1]["motivo_seguro"]),
                         ("id antigo", "", ""))
        self.assertEqual(ExportadorCsv().linhas(registros)[1]["ciclo"], 2)

    def test_csv_vazio_e_texto_com_virgula(self):
        self.assertEqual(ExportadorCsv().gerar([]), ",".join(COLUNAS) + "\n")
        texto = ExportadorCsv().gerar([registro(erro_comando='falha, "aspas"')])
        self.assertEqual(next(csv.DictReader(io.StringIO(texto)))["erro_comando"], 'falha, "aspas"')


class TestServicoComSqlite(BaseTemporaria):
    def test_atualizacoes_repetidas_nao_duplicam(self):
        caminho = self.pasta / "telemetria.json"
        caminho.write_text(json.dumps(telemetria(ciclo=4)), encoding="utf-8")
        repositorio = RepositorioHistoricoSqlite(self.banco)
        servico = ServicoSupervisor(LeitorTelemetria(caminho), ValidadorTelemetria(),
                                    DiagnosticoAquisicao(10, relogio_fixo(1)), repositorio)
        for _ in range(5):
            servico.atualizar()
        self.assertEqual(repositorio.contar(), 1)
        self.assertEqual([r.ciclo for r in servico.consultar_historico("s1")], [4])
        self.assertEqual(servico.sessoes(), ["s1"])

    def test_falha_de_persistencia_nao_esconde_telemetria(self):
        caminho = self.pasta / "telemetria.json"
        caminho.write_text(json.dumps(telemetria()), encoding="utf-8")

        class RepositorioQuebrado(RepositorioHistoricoSqlite):
            def registrar(self, registro):
                raise ErroSupervisor("disco cheio", PERSISTENCIA)

            def consultar(self, sessao=None, limite=None):
                raise ErroSupervisor("disco cheio", PERSISTENCIA)

        servico = ServicoSupervisor(LeitorTelemetria(caminho), ValidadorTelemetria(),
                                    DiagnosticoAquisicao(10, relogio_fixo(1)), RepositorioQuebrado(self.banco))
        resultado = servico.atualizar()
        self.assertIsNotNone(resultado.registro)
        self.assertEqual(resultado.diagnostico.idade_s, 1)
        self.assertIn("Histórico indisponível: disco cheio", resultado.diagnostico.mensagem)
        caminho.unlink()
        sem_dados = servico.atualizar()
        self.assertEqual(sem_dados.diagnostico.estado, "ausente")
        self.assertIn("disco cheio", sem_dados.diagnostico.mensagem)


class TestTelaComHistorico(BaseTemporaria):
    def executar_tela(self):
        from streamlit.testing.v1 import AppTest

        # As variáveis ficam ativas até o fim do teste: tela.run() posteriores releem o ambiente.
        ambiente = patch.dict(os.environ, {"POO_DADOS": str(self.dados), "POO_HISTORICO": str(self.banco)})
        ambiente.start()
        self.addCleanup(ambiente.stop)
        return AppTest.from_file(str(APP)).run(timeout=30)

    def test_reexecutar_e_reiniciar_a_tela_preserva_sem_duplicar(self):
        self.dados = self.pasta / "dados"
        self.dados.mkdir()
        (self.dados / "telemetria.json").write_text(json.dumps(telemetria(ciclo=1)), encoding="utf-8")
        tela = self.executar_tela()
        self.assertFalse(tela.exception)
        tela.run(timeout=30)  # atualização da mesma tela
        (self.dados / "telemetria.json").write_text(json.dumps(telemetria(ciclo=2)), encoding="utf-8")
        tela.run(timeout=30)
        self.assertEqual(RepositorioHistoricoSqlite(self.banco).contar(), 2)
        # "Reiniciar a tela": nova instância do app, mesmo banco; o histórico anterior aparece.
        reiniciada = self.executar_tela()
        self.assertEqual(RepositorioHistoricoSqlite(self.banco).contar(), 2, "reinício não duplica")
        historico = reiniciada.dataframe[-1].value
        self.assertEqual(list(historico["ciclo"]), [1, 2])
        self.assertIn("2 registro(s) consultado(s)", " ".join(c.value for c in reiniciada.caption))
        self.assertEqual(reiniciada.selectbox[0].value, "s1")
        self.assertEqual(len(reiniciada.get("download_button")), 1)

    def test_banco_invalido_mostra_erro_e_segue_em_memoria(self):
        self.dados = self.pasta / "dados"
        self.dados.mkdir()
        (self.dados / "telemetria.json").write_text(json.dumps(telemetria()), encoding="utf-8")
        self.banco = self.pasta / "lixo.sqlite"
        self.banco.write_text("isto não é um banco", encoding="utf-8")
        tela = self.executar_tela()
        self.assertFalse(tela.exception)
        self.assertTrue(any("não será persistido" in e.value for e in tela.error))
        self.assertTrue(tela.dataframe, "telemetria continua visível")


if __name__ == "__main__":
    unittest.main()
