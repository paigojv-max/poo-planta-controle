"""Regressão das regras de tools/progresso.py (cálculo, grupos e âncoras)."""

import json
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import progresso as pg  # noqa: E402


def item(ident, grupo="obrigatorio", estado="nao_iniciado", **extra):
    return {"id": ident, "secao": "4.1", "titulo": ident, "grupo": grupo, "estado": estado,
            "criterios": ["c"], "evidencias_esperadas": ["e"], **extra}


class TesteProgresso(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.dir = Path(self.tmp.name)

    def montar(self, itens, evidencias=""):
        req = self.dir / "r.json"
        ev = self.dir / "e.md"
        req.write_text(json.dumps({"itens": itens}), encoding="utf-8")
        ev.write_text(evidencias, encoding="utf-8")
        carregados = pg.carregar_itens(req)
        avisos = pg.aplicar_evidencias(carregados, *pg.ler_ancoras(ev))
        return carregados, avisos

    def test_validado_sem_ancora_conta_como_implementado(self):
        itens, avisos = self.montar([item("OBR-1", estado="validado")])
        self.assertEqual(itens[0].efetivo, "implementado")
        self.assertEqual(pg.resumir(itens, "obrigatorio")["percentual"], 0.0)
        self.assertEqual(len(avisos), 1)

    def test_validado_com_ancora_conta(self):
        itens, avisos = self.montar([item("OBR-1", estado="validado"), item("OBR-2")], "## [OBR-1] t\nprova\n")
        self.assertEqual(avisos, [])
        self.assertEqual(pg.resumir(itens, "obrigatorio")["percentual"], 50.0)

    def test_bonus_nao_altera_obrigatorio_e_checklist_fica_fora(self):
        itens, _ = self.montar(
            [item("OBR-1"), item("BON-1", "bonus", "validado"), item("CHK-1", "checklist", "validado")],
            "## [BON-1] t\nok\n## [CHK-1] t\nok\n")
        self.assertEqual(pg.resumir(itens, "obrigatorio")["total"], 1)
        self.assertEqual(pg.resumir(itens, "obrigatorio")["percentual"], 0.0)
        self.assertEqual(pg.resumir(itens, "bonus")["percentual"], 100.0)

    def test_conta_em_inclui_checklist_no_grupo_escolhido(self):
        itens, _ = self.montar([item("OBR-1"), item("CHK-1", "checklist", "validado", conta_em="obrigatorio")],
                               "## [CHK-1] t\nok\n")
        self.assertEqual(pg.resumir(itens, "obrigatorio")["total"], 2)
        self.assertEqual(pg.resumir(itens, "obrigatorio")["percentual"], 50.0)

    def test_esquema_invalido_levanta_erro(self):
        req = self.dir / "r.json"
        for itens in ([item("OBR-1"), item("OBR-1")], [item("OBR-1", estado="pronto")],
                      [item("OBR-1", conta_em="bonus")], [item("x")]):
            req.write_text(json.dumps({"itens": itens}), encoding="utf-8")
            with self.assertRaises(pg.ErroDeDados):
                pg.carregar_itens(req)

    def test_ancora_em_bloco_de_codigo_e_ignorada_e_orfa_e_avisada(self):
        itens, avisos = self.montar([item("OBR-1")], "```\n## [OBR-1] t\nx\n```\n## [OBR-9] t\ny\n")
        self.assertEqual(len(avisos), 1)
        self.assertIn("OBR-9", avisos[0])
        self.assertEqual(itens[0].efetivo, "nao_iniciado")

    def test_repo_real_esta_consistente(self):
        itens = pg.carregar_itens(pg.PASTA / "requisitos.json")
        avisos = pg.aplicar_evidencias(itens, *pg.ler_ancoras(pg.PASTA / "evidencias.md"))
        self.assertEqual(avisos, [])


if __name__ == "__main__":
    unittest.main()
