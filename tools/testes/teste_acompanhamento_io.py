"""Testes da gravação de estados e evidências (diretórios temporários, sem Streamlit)."""

import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import acompanhamento_io as gravacao  # noqa: E402
import progresso as pg  # noqa: E402

ITENS = [
    {"id": "OBR-01.1", "secao": "4.1", "titulo": "Primeiro", "grupo": "obrigatorio", "estado": "nao_iniciado",
     "criterios": ["c1"], "evidencias_esperadas": ["e1"]},
    {"id": "OBR-01.2", "secao": "4.1", "titulo": "Segundo", "grupo": "obrigatorio", "estado": "em_andamento",
     "criterios": ["c2"], "evidencias_esperadas": ["e2"]},
]


def requisitos_texto(quebra="\n"):
    """Mesmo formato do arquivo real: um item por linha."""
    linhas = [json.dumps(i, ensure_ascii=False) for i in ITENS]
    return '{\n  "versao": 1,\n  "itens": [\n    ' + (",\n    ".join(linhas)) + "\n  ]\n}\n".replace("\n", quebra) \
        if quebra == "\n" else ('{\r\n  "versao": 1,\r\n  "itens": [\r\n    ' + ",\r\n    ".join(linhas) + "\r\n  ]\r\n}\r\n")


class Base(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.req = Path(self.tmp.name) / "requisitos.json"
        self.ev = Path(self.tmp.name) / "evidencias.md"
        self.req.write_bytes(requisitos_texto().encode())
        self.ev.write_bytes(b"# Evidencias\n\n```\n## [OBR-01.1] em bloco\nx\n```\n\n## Registros\n")

    def ler(self, caminho):
        return caminho.read_bytes().decode("utf-8")

    def estado(self, ident):
        return {i.id: i.declarado for i in pg.carregar_itens(self.req)}[ident]


class TesteDefinirEstado(Base):
    def test_muda_so_a_linha_do_item(self):
        antes = self.ler(self.req)
        self.assertTrue(gravacao.definir_estado(self.req, self.ev, "OBR-01.1", "implementado"))
        depois = self.ler(self.req)
        self.assertEqual(self.estado("OBR-01.1"), "implementado")
        self.assertEqual(self.estado("OBR-01.2"), "em_andamento")
        self.assertEqual(antes.replace('"estado": "nao_iniciado"', '"estado": "implementado"'), depois)
        self.assertFalse((self.req.parent / "requisitos.json.tmp").exists())

    def test_mesmo_estado_nao_grava(self):
        antes = self.req.stat().st_mtime_ns
        self.assertFalse(gravacao.definir_estado(self.req, self.ev, "OBR-01.2", "em_andamento"))
        self.assertEqual(antes, self.req.stat().st_mtime_ns)

    def test_preserva_crlf(self):
        self.req.write_bytes(requisitos_texto("\r\n").encode())
        gravacao.definir_estado(self.req, self.ev, "OBR-01.1", "em_andamento")
        dados = self.req.read_bytes()
        self.assertEqual(dados.count(b"\r\n"), dados.count(b"\n"))

    def test_rejeita_estado_e_id_invalidos_sem_gravar(self):
        antes = self.ler(self.req)
        with self.assertRaises(gravacao.ErroDeValidacao):
            gravacao.definir_estado(self.req, self.ev, "OBR-01.1", "pronto")
        with self.assertRaises(gravacao.ErroDeGravacao):
            gravacao.definir_estado(self.req, self.ev, "OBR-99", "implementado")
        self.assertEqual(antes, self.ler(self.req))

    def test_validado_exige_ancora_valida(self):
        antes = self.ler(self.req)
        # sem âncora (a única âncora do arquivo está dentro de bloco de código)
        with self.assertRaises(gravacao.ErroDeValidacao):
            gravacao.definir_estado(self.req, self.ev, "OBR-01.1", "validado")
        # âncora vazia (só comentário)
        self.ev.write_text("## [OBR-01.1] t\n<!-- nada -->\n", encoding="utf-8")
        with self.assertRaises(gravacao.ErroDeValidacao):
            gravacao.definir_estado(self.req, self.ev, "OBR-01.1", "validado")
        # âncora de outro id
        self.ev.write_text("## [OBR-01.2] t\nprova\n", encoding="utf-8")
        with self.assertRaises(gravacao.ErroDeValidacao):
            gravacao.definir_estado(self.req, self.ev, "OBR-01.1", "validado")
        # âncora duplicada
        self.ev.write_text("## [OBR-01.1] t\nprova\n\n## [OBR-01.1] t\noutra\n", encoding="utf-8")
        with self.assertRaises(gravacao.ErroDeValidacao):
            gravacao.definir_estado(self.req, self.ev, "OBR-01.1", "validado")
        self.assertEqual(antes, self.ler(self.req))

    def test_validado_aceito_com_evidencia_e_contado_pelo_progresso(self):
        self.ev.write_text("## [OBR-01.1] t\n- make test: OK\n", encoding="utf-8")
        self.assertTrue(gravacao.definir_estado(self.req, self.ev, "OBR-01.1", "validado"))
        itens = pg.carregar_itens(self.req)
        pg.aplicar_evidencias(itens, *pg.ler_ancoras(self.ev))
        self.assertEqual(pg.resumir(itens, "obrigatorio")["contagem"]["validado"], 1)

    def test_conflito_por_hash_nao_grava(self):
        hash_lido = gravacao.hash_arquivo(self.req)
        self.req.write_bytes(self.req.read_bytes() + b"\n")  # alteração externa
        with self.assertRaises(gravacao.ConflitoDeArquivo):
            gravacao.definir_estado(self.req, self.ev, "OBR-01.1", "implementado", hash_lido)
        self.assertEqual(self.estado("OBR-01.1"), "nao_iniciado")

    def test_falha_no_replace_preserva_destino_e_remove_temporario(self):
        antes = self.req.read_bytes()
        with mock.patch("acompanhamento_io.os.replace", side_effect=OSError("disco cheio")):
            with self.assertRaises(gravacao.ErroDeGravacao):
                gravacao.definir_estado(self.req, self.ev, "OBR-01.1", "implementado")
        self.assertEqual(antes, self.req.read_bytes())
        self.assertFalse((self.req.parent / "requisitos.json.tmp").exists())

    def test_linha_fora_do_formato_e_recusada(self):
        multilinha = json.dumps({"versao": 1, "itens": ITENS}, ensure_ascii=False, indent=2)
        self.req.write_text(multilinha, encoding="utf-8")
        with self.assertRaises(gravacao.ErroDeGravacao):
            gravacao.definir_estado(self.req, self.ev, "OBR-01.1", "implementado")


class TesteSalvarEvidencia(Base):
    def test_cria_secao_no_fim_e_preserva_o_resto(self):
        antes = self.ler(self.ev)
        self.assertTrue(gravacao.salvar_evidencia(self.req, self.ev, "OBR-01.1", "- comando: make test\n- saída: OK"))
        depois = self.ler(self.ev)
        self.assertTrue(depois.startswith(antes.rstrip("\n")))
        conteudos, repetidos = pg.ler_ancoras(self.ev)
        self.assertEqual(conteudos["OBR-01.1"], "- comando: make test\n- saída: OK")
        self.assertEqual(repetidos, [])
        self.assertIn("## [OBR-01.1] Primeiro", depois)

    def test_atualiza_so_a_secao_do_id(self):
        gravacao.salvar_evidencia(self.req, self.ev, "OBR-01.1", "primeira")
        gravacao.salvar_evidencia(self.req, self.ev, "OBR-01.2", "do segundo")
        gravacao.salvar_evidencia(self.req, self.ev, "OBR-01.1", "revisada\ncom duas linhas")
        conteudos, repetidos = pg.ler_ancoras(self.ev)
        self.assertEqual(conteudos["OBR-01.1"], "revisada\ncom duas linhas")
        self.assertEqual(conteudos["OBR-01.2"], "do segundo")
        self.assertEqual(repetidos, [])
        self.assertEqual(self.ler(self.ev).count("## [OBR-01.1] Primeiro"), 1)

    def test_texto_igual_nao_grava(self):
        gravacao.salvar_evidencia(self.req, self.ev, "OBR-01.1", "igual")
        self.assertFalse(gravacao.salvar_evidencia(self.req, self.ev, "OBR-01.1", "igual"))

    def test_rejeita_vazio_comentario_e_id_inexistente(self):
        antes = self.ler(self.ev)
        for texto in ("", "   \n", "<!-- só comentário -->"):
            with self.assertRaises(gravacao.ErroDeValidacao):
                gravacao.salvar_evidencia(self.req, self.ev, "OBR-01.1", texto)
        with self.assertRaises(gravacao.ErroDeGravacao):
            gravacao.salvar_evidencia(self.req, self.ev, "OBR-99", "texto")
        self.assertEqual(antes, self.ler(self.ev))

    def test_recusa_texto_que_quebra_a_estrutura(self):
        gravacao.salvar_evidencia(self.req, self.ev, "OBR-01.2", "do segundo")
        antes = self.ler(self.ev)
        for texto in ("linha\n## [OBR-01.2] invasor\nx", "abre bloco\n```\nsem fechar"):
            with self.assertRaises(gravacao.ErroDeValidacao, msg=texto):
                gravacao.salvar_evidencia(self.req, self.ev, "OBR-01.1", texto)
        self.assertEqual(antes, self.ler(self.ev))

    def test_preserva_crlf_e_cria_arquivo_ausente(self):
        self.ev.write_bytes(b"# Evidencias\r\n\r\n## Registros\r\n")
        gravacao.salvar_evidencia(self.req, self.ev, "OBR-01.1", "a\nb")
        dados = self.ev.read_bytes()
        self.assertEqual(dados.count(b"\r\n"), dados.count(b"\n"))
        self.ev.unlink()
        gravacao.salvar_evidencia(self.req, self.ev, "OBR-01.1", "novo")
        self.assertEqual(pg.ler_ancoras(self.ev)[0]["OBR-01.1"], "novo")

    def test_conflito_por_hash_nao_grava(self):
        hash_lido = gravacao.hash_arquivo(self.ev)
        self.ev.write_bytes(self.ev.read_bytes() + b"mudou\n")
        antes = self.ev.read_bytes()
        with self.assertRaises(gravacao.ConflitoDeArquivo):
            gravacao.salvar_evidencia(self.req, self.ev, "OBR-01.1", "texto", hash_lido)
        self.assertEqual(antes, self.ev.read_bytes())

    def test_ancora_duplicada_preexistente_e_recusada(self):
        self.ev.write_text("## [OBR-01.1] t\na\n\n## [OBR-01.1] t\nb\n", encoding="utf-8")
        antes = self.ler(self.ev)
        with self.assertRaises(gravacao.ErroDeGravacao):
            gravacao.salvar_evidencia(self.req, self.ev, "OBR-01.1", "novo")
        self.assertEqual(antes, self.ler(self.ev))

    def test_evidencia_de_item_validado_continua_valida_apos_edicao(self):
        gravacao.salvar_evidencia(self.req, self.ev, "OBR-01.1", "v1")
        gravacao.definir_estado(self.req, self.ev, "OBR-01.1", "validado")
        gravacao.salvar_evidencia(self.req, self.ev, "OBR-01.1", "v2")
        itens = pg.carregar_itens(self.req)
        self.assertEqual(pg.aplicar_evidencias(itens, *pg.ler_ancoras(self.ev)), [])


if __name__ == "__main__":
    unittest.main()
