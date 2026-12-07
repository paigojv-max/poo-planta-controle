"""Caminho planta -> controlador C++ -> telemetria com a planta real e o binário."""

import json
import os
from pathlib import Path
import subprocess
import tempfile
import unittest

from planta.simulador import Planta, gravar_json


class TestIntegracaoControlador(unittest.TestCase):
    """Executa ciclos reais com semente fixa em diretório temporário."""

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.dados = Path(self.tmp.name)
        self.planta = Planta(seed=11, sessao="integracao")

    def passo_planta(self, planta=None):
        """Avança a planta um ciclo e publica planta.json.

        Parametros:
            planta: planta a avançar (padrão: a do teste).

        Retorno:
            Snapshot publicado.
        """
        planta = planta or self.planta
        estado = planta.passo(self.dados / "comando_planta.json")
        gravar_json(self.dados / "planta.json", estado)
        return estado

    def controlador(self, *extras):
        """Executa o controlador uma vez.

        Parametros:
            extras: argumentos adicionais da CLI.

        Retorno:
            subprocess.CompletedProcess com código e saídas.
        """
        binario = os.environ.get("POO_CONTROLADOR", str(Path("build/controlador").resolve()))
        return subprocess.run([binario, "--dados", str(self.dados), "--uma-vez", *extras],
                              capture_output=True, text=True, timeout=10)

    def ler(self, nome):
        return json.loads((self.dados / nome).read_text(encoding="utf-8"))

    def test_comando_confirmado_altera_proxima_leitura(self):
        inicial = self.passo_planta()
        self.assertEqual(self.controlador().returncode, 0)
        comando = self.ler("comando_planta.json")
        self.assertEqual(comando["id"], 1)
        confirmado = self.passo_planta()
        self.assertIsNone(confirmado["erro_comando"])
        self.assertEqual(confirmado["ultimo_comando"], 1)
        self.assertEqual(confirmado["atuadores"], comando["atuadores"])
        self.assertEqual(self.controlador().returncode, 0)
        telemetria = self.ler("telemetria.json")
        self.assertEqual(telemetria["comando_avaliado"]["estado"], "confirmado")
        self.assertEqual(telemetria["atuadores"], comando["atuadores"])
        self.assertEqual(telemetria["comando_emitido"]["id"], 2)
        # Nível inicial (~50 %) abaixo do setpoint: o proporcional liga a bomba e o nível sobe.
        self.assertGreater(telemetria["leituras"][0]["valor"], inicial["leituras"][0]["valor"])

    def test_varios_ciclos_mantem_ids_crescentes_sem_estado_seguro(self):
        ids = []
        for _ in range(8):
            estado = self.passo_planta()
            self.assertEqual(self.controlador().returncode, 0)
            ids.append(self.ler("comando_planta.json")["id"])
        self.assertEqual(ids, sorted(set(ids)), "um id novo e crescente por ciclo confirmado")
        self.assertIsNone(estado["motivo_seguro"], "controle contínuo não deixa o comando expirar")

    def test_comando_nao_confirmado_expira_apos_cinco_ciclos(self):
        self.passo_planta()
        self.controlador()
        estados = []
        for _ in range(5):
            # A planta não recebe o comando (o controlador não o republica enquanto pendente).
            (self.dados / "comando_planta.json").unlink(missing_ok=True)
            self.passo_planta()
            self.assertEqual(self.controlador().returncode, 0)
            estados.append(self.ler("telemetria.json")["comando_avaliado"]["estado"])
        self.assertEqual(estados, ["pendente"] * 4 + ["expirado"])
        self.assertEqual(self.ler("comando_planta.json")["id"], 2)

    def test_reinicio_da_planta_reinicia_ids(self):
        self.passo_planta()
        self.controlador()
        self.passo_planta()
        self.controlador()
        self.assertEqual(self.ler("comando_planta.json")["id"], 2)
        nova = Planta(seed=11, sessao="integracao-2")
        self.passo_planta(nova)
        resultado = self.controlador()
        self.assertEqual(resultado.returncode, 0)
        self.assertIn("nova sessao", resultado.stderr)
        comando = self.ler("comando_planta.json")
        self.assertEqual((comando["sessao"], comando["id"]), ("integracao-2", 1))
        self.assertIsNone(self.passo_planta(nova)["erro_comando"], "a nova planta aceita o id 1")

    def test_arquivo_invalido_e_recuperacao(self):
        self.passo_planta()
        self.controlador()
        anterior = self.ler("telemetria.json")
        (self.dados / "planta.json").write_text('{"versao": 1', encoding="utf-8")
        resultado = self.controlador()
        self.assertEqual(resultado.returncode, 2)
        self.assertIn("[invalida]", resultado.stderr)
        self.assertEqual(self.ler("telemetria.json"), anterior)
        self.passo_planta()
        self.assertEqual(self.controlador().returncode, 0)
        self.assertEqual(self.ler("telemetria.json")["ciclo"], 2)

    def test_politica_invalida_na_cli(self):
        self.passo_planta()
        resultado = self.controlador("--politica", "pid")
        self.assertEqual(resultado.returncode, 64)
        self.assertFalse((self.dados / "telemetria.json").exists())

    def test_politica_ligadesliga_pela_cli(self):
        self.passo_planta()
        self.assertEqual(self.controlador("--politica", "ligadesliga").returncode, 0)
        self.assertEqual(self.ler("telemetria.json")["politica"], "ligadesliga")
        self.assertEqual(self.ler("comando_planta.json")["atuadores"], {"bomba": 100.0, "aquecedor": 100.0})


if __name__ == "__main__":
    unittest.main()
