"""Testes de ConfiguracaoSupervisor, LeitorTelemetria e ValidadorTelemetria."""

import json
import math
from pathlib import Path
import tempfile
import unittest

from apoio_supervisor import INSTANTE, telemetria
from supervisor.configuracao import ConfiguracaoSupervisor
from supervisor.erros import AUSENTE, INVALIDA, ErroSupervisor
from supervisor.leitor_telemetria import LeitorTelemetria
from supervisor.validador_telemetria import ValidadorTelemetria


class TestConfiguracaoSupervisor(unittest.TestCase):
    def test_padroes_e_ambiente(self):
        config = ConfiguracaoSupervisor.do_ambiente({})
        self.assertEqual(config.diretorio_dados, Path("dados"))
        self.assertEqual(config.caminho_telemetria, Path("dados/telemetria.json"))
        self.assertEqual(config.prazo_obsolescencia_s, 10)
        self.assertEqual(config.caminho_banco, Path("historico/supervisor.sqlite"))
        self.assertEqual(ConfiguracaoSupervisor.do_ambiente({"POO_DADOS": "/a/dados"}).caminho_banco,
                         Path("/a/historico/supervisor.sqlite"), "banco ao lado, nunca dentro de POO_DADOS")
        config = ConfiguracaoSupervisor.do_ambiente({"POO_DADOS": "/x", "POO_HISTORICO": "/y/h.db"})
        self.assertEqual((config.diretorio_dados, config.caminho_banco), (Path("/x"), Path("/y/h.db")))

    def test_recusa_prazo_e_intervalo_invalidos(self):
        for valor in (0, -1, math.nan, math.inf, True, "10"):
            with self.subTest(valor=valor):
                with self.assertRaises(ErroSupervisor):
                    ConfiguracaoSupervisor(Path("d"), Path("b"), prazo_obsolescencia_s=valor)
                with self.assertRaises(ErroSupervisor):
                    ConfiguracaoSupervisor(Path("d"), Path("b"), intervalo_atualizacao_s=valor)
        self.assertEqual(ConfiguracaoSupervisor(Path("d"), Path("b"), 0.5, 0.1).prazo_obsolescencia_s, 0.5)


class TestLeitorTelemetria(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.caminho = Path(self.tmp.name) / "telemetria.json"
        self.leitor = LeitorTelemetria(self.caminho)

    def test_le_documento_sem_interpretar(self):
        self.caminho.write_text('{"ciclo": 3}', encoding="utf-8")
        self.assertEqual(self.leitor.ler(), {"ciclo": 3})
        self.caminho.write_text("null", encoding="utf-8")
        self.assertIsNone(self.leitor.ler(), "null é JSON válido; a recusa cabe ao validador")

    def test_ausente(self):
        with self.assertRaises(ErroSupervisor) as contexto:
            self.leitor.ler()
        self.assertEqual(contexto.exception.categoria, AUSENTE)

    def test_invalido_inclusive_nan_e_bytes(self):
        for conteudo in ("", "{", '{"a": NaN}', '{"a": Infinity}', "{} x"):
            with self.subTest(conteudo=conteudo):
                self.caminho.write_text(conteudo, encoding="utf-8")
                with self.assertRaises(ErroSupervisor) as contexto:
                    self.leitor.ler()
                self.assertEqual(contexto.exception.categoria, INVALIDA)
        self.caminho.write_bytes(b"\xff\xfe{")
        with self.assertRaises(ErroSupervisor):
            self.leitor.ler()


class TestValidadorTelemetria(unittest.TestCase):
    def setUp(self):
        self.validador = ValidadorTelemetria()

    def recusa(self, documento, caso):
        with self.subTest(caso=caso):
            with self.assertRaises(ErroSupervisor) as contexto:
                self.validador.validar(documento)
            self.assertEqual(contexto.exception.categoria, INVALIDA)

    def test_converte_telemetria_completa(self):
        registro = self.validador.validar(telemetria())
        self.assertEqual((registro.sessao, registro.ciclo), ("s1", 12))
        self.assertEqual(registro.instante, INSTANTE)
        self.assertEqual(registro.leitura("nivel").valor, 48.5)
        self.assertEqual(registro.leitura("temperatura").unidade, "C")
        self.assertIsNone(registro.leitura("pressao"))
        self.assertEqual((registro.bomba, registro.aquecedor, registro.ultimo_comando), (33.3, 53.3, 4))
        self.assertEqual(registro.alarmes[0].codigo, "NIVEL_BAIXO")
        self.assertEqual(registro.comando_avaliado.estado, "confirmado")
        self.assertEqual((registro.comando_emitido.id, registro.comando_emitido.bomba), (5, 40.0))
        self.assertEqual(registro.politica, "proporcional")

    def test_extensoes_sao_opcionais_e_fronteiras_aceitas(self):
        documento = telemetria(alarmes=[], erro_comando="id antigo", motivo_seguro="comando_expirado")
        for chave in ("diagnostico", "politica", "comando_avaliado", "comando_emitido", "idade_s"):
            documento.pop(chave)
        documento["leituras"][0]["valor"] = 0
        documento["leituras"][1]["valor"] = 100
        documento["atuadores"] = {"bomba": 100, "aquecedor": 0}
        registro = self.validador.validar(documento)
        self.assertEqual(registro.alarmes, ())
        self.assertIsNone(registro.comando_emitido)
        self.assertEqual((registro.leitura("nivel").valor, registro.leitura("temperatura").valor), (0.0, 100.0))
        self.assertEqual(registro.motivo_seguro, "comando_expirado")

    def test_recusa_documento_e_envelope(self):
        for documento in (None, [], {}, 3, "x"):
            self.recusa(documento, f"documento {documento!r}")
        casos = {"versao": [True, 2, 1.0], "sessao": ["", 5], "ciclo": [0, -1, True, "12", 1.5],
                 "timestamp": ["2026-10-21T18:00:00", "2026-13-01T00:00:00Z", 5],
                 "ultimo_comando": [-1, False], "erro_comando": [3], "motivo_seguro": [1],
                 "alarmes": [None, {}], "diagnostico": ["talvez"], "politica": [3],
                 "atuadores": [None, {"bomba": 1}, {"bomba": 1, "aquecedor": 1, "x": 1}]}
        for chave, valores in casos.items():
            for valor in valores:
                self.recusa(telemetria(**{chave: valor}), f"{chave}={valor!r}")
        for chave in ("versao", "sessao", "ciclo", "timestamp", "leituras", "atuadores", "ultimo_comando",
                      "erro_comando", "motivo_seguro", "alarmes"):
            documento = telemetria()
            documento.pop(chave)
            self.recusa(documento, f"sem {chave}")

    def test_recusa_leituras_alarmes_e_comandos(self):
        def mutar(alterar, caso):
            documento = telemetria()
            alterar(documento)
            self.recusa(documento, caso)

        mutar(lambda d: d["leituras"][0].update(unidade="C"), "nível em C")
        mutar(lambda d: d["leituras"][1].update(unidade="%"), "temperatura em %")
        mutar(lambda d: d["leituras"][0].update(tipo="pressao"), "tipo desconhecido")
        mutar(lambda d: d["leituras"][0].update(valor=100.01), "acima de 100")
        mutar(lambda d: d["leituras"][0].update(valor=-0.01), "abaixo de 0")
        mutar(lambda d: d["leituras"][0].update(valor=True), "valor booleano")
        mutar(lambda d: d["leituras"][0].update(valor="48"), "valor texto")
        mutar(lambda d: d["leituras"][0].update(valor=math.inf), "valor infinito")
        mutar(lambda d: d["leituras"][0].update(status="falha", valor=None), "sensor em falha")
        mutar(lambda d: d["leituras"].pop(), "falta temperatura")
        mutar(lambda d: d["leituras"].append(dict(d["leituras"][0])), "nível repetido")
        mutar(lambda d: d.update(leituras="x"), "leituras texto")
        mutar(lambda d: d["alarmes"][0].update(severidade="grave"), "severidade desconhecida")
        mutar(lambda d: d["alarmes"][0].pop("codigo"), "alarme sem código")
        mutar(lambda d: d["comando_emitido"].update(estado="aplicado"), "estado de comando")
        mutar(lambda d: d["comando_emitido"].update(id=0), "id zero")
        mutar(lambda d: d["comando_avaliado"]["atuadores"].update(bomba=101), "comando fora da faixa")

    def test_json_da_planta_com_alarmes_e_aceito(self):
        # Mesmo formato do teste original: snapshot da planta acrescido de "alarmes".
        documento = json.loads(json.dumps(telemetria()))
        for chave in ("diagnostico", "idade_s", "prazo_obsolescencia_s", "politica", "comando_avaliado",
                      "comando_emitido"):
            documento.pop(chave)
        documento["motivo_seguro"] = "sem_arquivo"
        self.assertEqual(self.validador.validar(documento).motivo_seguro, "sem_arquivo")


if __name__ == "__main__":
    unittest.main()
