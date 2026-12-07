"""Testes de DiagnosticoAquisicao, RepositorioHistoricoMemoria, ServicoSupervisor e componentes."""

import json
from pathlib import Path
import tempfile
import unittest

from apoio_supervisor import relogio_fixo, telemetria
from supervisor.diagnostico_aquisicao import DiagnosticoAquisicao
from supervisor.erros import AUSENTE, INVALIDA, ErroSupervisor
from supervisor.interface.componentes import serie_grandeza, tabela_leituras, texto_comando
from supervisor.leitor_telemetria import LeitorTelemetria
from supervisor.repositorio_historico import RepositorioHistoricoMemoria
from supervisor.servico_supervisor import ServicoSupervisor
from supervisor.validador_telemetria import ValidadorTelemetria


def registro(**alteracoes):
    return ValidadorTelemetria().validar(telemetria(**alteracoes))


class TestDiagnosticoAquisicao(unittest.TestCase):
    def test_idade_e_fronteira_do_prazo(self):
        for segundos, esperado in ((0, "ok"), (10, "ok"), (10.5, "obsoleta"), (11, "obsoleta"), (-3, "ok")):
            with self.subTest(segundos=segundos):
                diagnostico = DiagnosticoAquisicao(10, relogio_fixo(segundos)).avaliar(registro())
                self.assertEqual(diagnostico.estado, esperado)
                self.assertEqual(diagnostico.idade_s, segundos)

    def test_falhas(self):
        diagnostico = DiagnosticoAquisicao(10, relogio_fixo())
        ausente = diagnostico.de_falha(ErroSupervisor("x", AUSENTE))
        self.assertEqual((ausente.estado, ausente.idade_s), ("ausente", None))
        self.assertIn("indisponível", ausente.mensagem)
        invalida = diagnostico.de_falha(ErroSupervisor("motivo", INVALIDA))
        self.assertEqual(invalida.estado, "invalida")
        self.assertIn("motivo", invalida.mensagem)


class TestRepositorioHistoricoMemoria(unittest.TestCase):
    def test_deduplica_por_sessao_e_ciclo(self):
        repositorio = RepositorioHistoricoMemoria()
        self.assertTrue(repositorio.registrar(registro(ciclo=1)))
        self.assertFalse(repositorio.registrar(registro(ciclo=1, timestamp="2026-10-21T18:00:05Z")))
        self.assertTrue(repositorio.registrar(registro(ciclo=2)))
        self.assertTrue(repositorio.registrar(registro(sessao="s2", ciclo=1)))
        self.assertEqual([(r.sessao, r.ciclo) for r in repositorio.consultar()], [("s1", 1), ("s1", 2), ("s2", 1)])
        self.assertEqual([r.ciclo for r in repositorio.consultar(sessao="s1")], [1, 2])
        self.assertEqual([r.ciclo for r in repositorio.consultar(sessao="s1", limite=1)], [2])
        self.assertEqual(repositorio.consultar(limite=0), [])
        self.assertEqual(repositorio.sessoes(), ["s1", "s2"])


class TestServicoSupervisor(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.caminho = Path(self.tmp.name) / "telemetria.json"
        self.repositorio = RepositorioHistoricoMemoria()
        self.servico = ServicoSupervisor(LeitorTelemetria(self.caminho), ValidadorTelemetria(),
                                         DiagnosticoAquisicao(10, relogio_fixo(2)), self.repositorio)

    def publicar(self, **alteracoes):
        self.caminho.write_text(json.dumps(telemetria(**alteracoes)), encoding="utf-8")

    def test_ausente_nao_registra(self):
        resultado = self.servico.atualizar()
        self.assertEqual(resultado.diagnostico.estado, "ausente")
        self.assertIsNone(resultado.registro)
        self.assertEqual(self.repositorio.consultar(), [])

    def test_registra_uma_vez_por_ciclo_e_mantem_historico_apos_falha(self):
        self.publicar(ciclo=1)
        primeiro = self.servico.atualizar()
        self.assertTrue(primeiro.novo_registro)
        self.assertEqual(primeiro.diagnostico.estado, "ok")
        self.assertEqual(primeiro.diagnostico.idade_s, 2)
        # Atualizações repetidas da tela com o mesmo snapshot não duplicam.
        for _ in range(3):
            self.assertFalse(self.servico.atualizar().novo_registro)
        self.publicar(ciclo=2)
        self.assertEqual([r.ciclo for r in self.servico.atualizar().historico], [1, 2])
        # Arquivo inválido: diagnóstico de erro, histórico preservado, nada registrado.
        self.caminho.write_text("{", encoding="utf-8")
        falha = self.servico.atualizar()
        self.assertEqual(falha.diagnostico.estado, "invalida")
        self.assertIsNone(falha.registro)
        self.assertEqual([r.ciclo for r in falha.historico], [1, 2])
        self.assertEqual(len(self.repositorio.consultar()), 2)

    def test_historico_limitado_a_sessao_atual(self):
        self.publicar(ciclo=5)
        self.servico.atualizar()
        self.publicar(sessao="nova", ciclo=1)
        resultado = self.servico.atualizar()
        self.assertEqual([(r.sessao, r.ciclo) for r in resultado.historico], [("nova", 1)])

    def test_obsoleta_e_registrada_mas_sinalizada(self):
        servico = ServicoSupervisor(LeitorTelemetria(self.caminho), ValidadorTelemetria(),
                                    DiagnosticoAquisicao(10, relogio_fixo(60)), self.repositorio)
        self.publicar()
        resultado = servico.atualizar()
        self.assertEqual(resultado.diagnostico.estado, "obsoleta")
        self.assertIsNotNone(resultado.registro)


class TestComponentes(unittest.TestCase):
    def test_tabela_series_e_texto_do_comando(self):
        r = registro()
        tabela = tabela_leituras(r)
        self.assertEqual(list(tabela["tag"]), ["LT-01", "TT-01"])
        self.assertEqual(list(tabela["unidade"]), ["%", "C"])
        self.assertEqual(list(tabela["valor"]), [48.5, 26.2])
        historico = [registro(ciclo=c, leituras=[
            {"tag": "LT-01", "tipo": "nivel", "valor": float(c), "unidade": "%", "status": "operando"},
            {"tag": "TT-01", "tipo": "temperatura", "valor": 20.0 + c, "unidade": "C", "status": "operando"}])
            for c in (1, 2, 3)]
        nivel = serie_grandeza(historico, "nivel")
        self.assertEqual(list(nivel.index), [1, 2, 3])
        self.assertEqual(list(nivel["Nível (%)"]), [1.0, 2.0, 3.0])
        self.assertEqual(list(serie_grandeza(historico, "temperatura")["Temperatura (C)"]), [21.0, 22.0, 23.0])
        self.assertTrue(serie_grandeza([], "nivel").empty)
        self.assertEqual(texto_comando(None), "—")
        self.assertIn("id 5", texto_comando(r.comando_emitido))
        self.assertIn("pendente", texto_comando(r.comando_emitido))


if __name__ == "__main__":
    unittest.main()
