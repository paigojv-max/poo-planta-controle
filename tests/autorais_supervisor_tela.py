"""Caminho completo planta -> controlador C++ -> telemetria -> tela (AppTest)."""

import json
import os
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

from apoio_supervisor import telemetria
from planta.simulador import Planta, gravar_json

APP = Path(__file__).resolve().parents[1] / "supervisor" / "app.py"


def executar_tela(diretorio, banco):
    """Executa o app com AppTest.

    Parametros:
        diretorio: valor de POO_DADOS.
        banco: valor de POO_HISTORICO.

    Retorno:
        AppTest após uma execução.
    """
    from streamlit.testing.v1 import AppTest

    with patch.dict(os.environ, {"POO_DADOS": str(diretorio), "POO_HISTORICO": str(banco)}):
        return AppTest.from_file(str(APP)).run(timeout=30)


def textos(tela):
    blocos = [*tela.markdown, *tela.caption, *tela.success, *tela.warning, *tela.error, *tela.info]
    return " ".join(str(bloco.value) for bloco in blocos)


class TestTelaSupervisor(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.dados = Path(self.tmp.name) / "dados"
        self.dados.mkdir()
        self.banco = Path(self.tmp.name) / "historico" / "h.sqlite"

    def test_caminho_completo_ate_a_tela(self):
        planta = Planta(seed=3, sessao="ponta-a-ponta")
        binario = os.environ.get("POO_CONTROLADOR", str(Path("build/controlador").resolve()))
        for _ in range(2):
            gravar_json(self.dados / "planta.json", planta.passo(self.dados / "comando_planta.json"))
            subprocess.run([binario, "--dados", str(self.dados), "--uma-vez"], check=True,
                           capture_output=True, timeout=10)
        esperada = json.loads((self.dados / "telemetria.json").read_text(encoding="utf-8"))
        antes = {p.name: p.stat().st_mtime_ns for p in self.dados.iterdir()}

        tela = executar_tela(self.dados, self.banco)

        self.assertFalse(tela.exception)
        conteudo = tela.dataframe[0].value.to_string()
        self.assertIn(str(esperada["leituras"][0]["valor"]), conteudo, "leitura do controlador chega à tabela")
        self.assertIn("%", conteudo)
        self.assertEqual(tela.success[0].value.split(":")[0], "Aquisição recente")
        metricas = {m.label: m.value for m in tela.metric}
        self.assertIn("Idade da aquisição", metricas)
        self.assertEqual(metricas["Último comando confirmado"], str(esperada["ultimo_comando"]))
        self.assertIn("confirmado", textos(tela), "confirmação do comando visível")
        self.assertEqual(len(tela.get("vega_lite_chart")), 2, "um gráfico por grandeza")
        depois = {p.name: p.stat().st_mtime_ns for p in self.dados.iterdir()}
        self.assertEqual(antes, depois, "o supervisor não escreve no diretório de integração")

    def test_alarme_e_dado_obsoleto_visiveis(self):
        gravar_json(self.dados / "telemetria.json", telemetria(alarmes=[
            {"codigo": "TEMPERATURA_ALTA", "mensagem": "Temperatura acima do limite definido",
             "severidade": "critico"}]))
        tela = executar_tela(self.dados, self.banco)
        self.assertFalse(tela.exception)
        self.assertTrue(any("TEMPERATURA_ALTA" in e.value for e in tela.error), "alarme crítico como erro")
        self.assertTrue(any("obsoleta" in w.value for w in tela.warning), "timestamp antigo sinalizado")

    def test_sem_alarmes_e_estado_seguro(self):
        documento = telemetria(alarmes=[], motivo_seguro="comando_expirado", erro_comando="id antigo")
        gravar_json(self.dados / "telemetria.json", documento)
        tela = executar_tela(self.dados, self.banco)
        self.assertIn("Nenhum alarme ativo.", [s.value for s in tela.success])
        avisos = " ".join(w.value for w in tela.warning)
        self.assertIn("comando_expirado", avisos)
        self.assertIn("id antigo", avisos)


if __name__ == "__main__":
    unittest.main()
