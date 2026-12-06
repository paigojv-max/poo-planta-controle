"""Mostra o progresso do checklist do projeto a partir de docs/acompanhamento/.

Somente itens `validado` contam. Um item só é validado se houver, em
evidencias.md, uma seção `## [ID] título` com conteúdo. O percentual mede o
checklist e não é nota acadêmica.
"""

import argparse
from dataclasses import dataclass, field
import json
from pathlib import Path
import re
import sys

RAIZ = Path(__file__).resolve().parents[1]
PASTA = RAIZ / "docs" / "acompanhamento"
ESTADOS = ["nao_iniciado", "em_andamento", "implementado", "validado"]
ROTULOS = {"nao_iniciado": "não iniciado", "em_andamento": "em andamento",
           "implementado": "implementado", "validado": "validado"}
GRUPOS = ["obrigatorio", "bonus", "checklist"]
PERCENTUAIS = ["obrigatorio", "bonus"]  # grupos que geram percentual
ANCORA = re.compile(r"^##\s+\[([A-Z]+-\d+(?:\.\d+)*)\]\s+(\S.*)$")
LARGURA_BARRA = 30


class ErroDeDados(Exception):
    """Arquivo de requisitos ilegível ou fora do esquema."""


@dataclass
class Item:
    """Item de acompanhamento já validado quanto ao esquema.

    Atributos:
        id: identificador único (também usado na âncora de evidências).
        secao: seção do enunciado de onde o item foi extraído.
        titulo: descrição curta.
        grupo: obrigatorio, bonus ou checklist.
        declarado: estado escrito no JSON.
        conta_em: grupo percentual que recebe um item de checklist, se houver.
        criterios: condições objetivas de conclusão.
        evidencias_esperadas: o que deve ser registrado como prova.
        efetivo: estado usado no cálculo (validado sem âncora vira implementado).
        problema: motivo do rebaixamento, vazio se não houve.
    """
    id: str
    secao: str
    titulo: str
    grupo: str
    declarado: str
    conta_em: str | None
    criterios: list
    evidencias_esperadas: list
    efetivo: str = ""
    problema: str = field(default="")

    @property
    def grupo_percentual(self):
        """Grupo cujo percentual inclui o item, ou None se não conta em nenhum."""
        if self.grupo in PERCENTUAIS:
            return self.grupo
        return self.conta_em


def carregar_itens(caminho):
    """Lê e valida o esquema de requisitos.json.

    Parametros:
        caminho: Path do arquivo de requisitos.

    Retorno:
        Lista de Item na ordem do arquivo.

    Excecoes:
        ErroDeDados: arquivo ausente, JSON inválido, campo faltando, estado ou
            grupo desconhecido, ou id repetido.
    """
    try:
        bruto = json.loads(caminho.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as erro:
        raise ErroDeDados(f"{caminho}: {erro}") from erro
    if not isinstance(bruto, dict) or not isinstance(bruto.get("itens"), list):
        raise ErroDeDados(f"{caminho}: esperado objeto com a lista 'itens'.")
    itens, vistos = [], set()
    for posicao, dado in enumerate(bruto["itens"], start=1):
        if not isinstance(dado, dict):
            raise ErroDeDados(f"item {posicao}: esperado objeto.")
        for campo in ("id", "secao", "titulo", "grupo", "estado", "criterios", "evidencias_esperadas"):
            if campo not in dado:
                raise ErroDeDados(f"item {posicao}: falta o campo '{campo}'.")
        ident = dado["id"]
        if not isinstance(ident, str) or not re.fullmatch(r"[A-Z]+-\d+(\.\d+)*", ident):
            raise ErroDeDados(f"item {posicao}: id inválido {ident!r}.")
        if ident in vistos:
            raise ErroDeDados(f"{ident}: id repetido.")
        vistos.add(ident)
        if dado["estado"] not in ESTADOS:
            raise ErroDeDados(f"{ident}: estado desconhecido {dado['estado']!r}.")
        if dado["grupo"] not in GRUPOS:
            raise ErroDeDados(f"{ident}: grupo desconhecido {dado['grupo']!r}.")
        conta_em = dado.get("conta_em")
        if conta_em is not None and (dado["grupo"] != "checklist" or conta_em not in PERCENTUAIS):
            raise ErroDeDados(f"{ident}: conta_em só vale em checklist e deve ser obrigatorio ou bonus.")
        if not dado["criterios"] or not dado["evidencias_esperadas"]:
            raise ErroDeDados(f"{ident}: critérios e evidências esperadas não podem ser vazios.")
        itens.append(Item(ident, dado["secao"], dado["titulo"], dado["grupo"], dado["estado"],
                          conta_em, dado["criterios"], dado["evidencias_esperadas"]))
    return itens


def ler_ancoras(caminho):
    """Extrai as seções `## [ID] título` de evidencias.md.

    Cabeçalhos dentro de blocos de código são ignorados. O conteúdo de uma
    seção vai até o próximo cabeçalho de nível 1 ou 2; comentários HTML e linhas
    em branco não contam como conteúdo.

    Parametros:
        caminho: Path de evidencias.md.

    Retorno:
        Tupla (conteudos, repetidos): dict id -> texto útil, e lista de ids
        com mais de uma âncora.
    """
    try:
        linhas = caminho.read_text(encoding="utf-8").splitlines()
    except OSError:
        return {}, []
    secoes, repetidos, atual, em_bloco = {}, [], None, False
    for linha in linhas:
        if linha.lstrip().startswith("```"):
            em_bloco = not em_bloco
        elif not em_bloco and re.match(r"^#{1,2}\s", linha):
            achado = ANCORA.match(linha)
            atual = achado.group(1) if achado else None
            if achado:
                if atual in secoes:
                    repetidos.append(atual)
                secoes.setdefault(atual, [])
            continue
        if atual is not None and atual not in repetidos:
            secoes[atual].append(linha)
    conteudos = {}
    for ident, corpo in secoes.items():
        texto = re.sub(r"<!--.*?-->", "", "\n".join(corpo), flags=re.S)
        conteudos[ident] = texto.strip()
    return conteudos, repetidos


def aplicar_evidencias(itens, conteudos, repetidos):
    """Define o estado efetivo de cada item e coleta inconsistências.

    Parametros:
        itens: lista de Item.
        conteudos: resultado de ler_ancoras.
        repetidos: ids com âncora duplicada.

    Retorno:
        Lista de mensagens de inconsistência.
    """
    avisos = []
    for item in itens:
        item.efetivo = item.declarado
        if item.declarado != "validado":
            continue
        if item.id in repetidos:
            item.problema = "âncora duplicada em evidencias.md"
        elif item.id not in conteudos:
            item.problema = f"sem âncora '## [{item.id}] título' em evidencias.md"
        elif not conteudos[item.id]:
            item.problema = "âncora sem conteúdo em evidencias.md"
        if item.problema:
            item.efetivo = "implementado"
            avisos.append(f"{item.id}: declarado validado, contado como implementado ({item.problema}).")
    ids = {item.id for item in itens}
    for ident in sorted(set(conteudos) - ids):
        avisos.append(f"{ident}: âncora em evidencias.md sem item correspondente em requisitos.json.")
    return avisos


def resumir(itens, grupo):
    """Conta estados efetivos dos itens que entram no percentual de um grupo.

    Parametros:
        itens: lista de Item.
        grupo: obrigatorio ou bonus.

    Retorno:
        Dict com total, contagem por estado e percentual (0 se não há itens).
    """
    alvo = [i for i in itens if i.grupo_percentual == grupo]
    contagem = {e: sum(1 for i in alvo if i.efetivo == e) for e in ESTADOS}
    total = len(alvo)
    percentual = 100.0 * contagem["validado"] / total if total else 0.0
    return {"total": total, "contagem": contagem, "percentual": percentual}


def barra(percentual, cheio, vazio):
    """Desenha a barra de progresso com LARGURA_BARRA posições."""
    preenchido = int(percentual / 100 * LARGURA_BARRA)
    return cheio * preenchido + vazio * (LARGURA_BARRA - preenchido)


def pct(valor):
    """Formata percentual com vírgula decimal."""
    return f"{valor:.1f}%".replace(".", ",")


def linha_resumo(rotulo, resumo, cheio, vazio):
    """Monta as duas linhas de um bloco de percentual."""
    c = resumo["contagem"]
    detalhe = (f"validados {c['validado']} · implementados {c['implementado']} · "
               f"em andamento {c['em_andamento']} · não iniciados {c['nao_iniciado']}")
    return [f"{rotulo}", f"  [{barra(resumo['percentual'], cheio, vazio)}] {pct(resumo['percentual'])} "
            f"({c['validado']}/{resumo['total']})", f"  {detalhe}"]


def listar(itens, detalhado):
    """Lista itens com estado, título e, se detalhado, o que falta comprovar."""
    saida = []
    for item in itens:
        saida.append(f"  - {item.id} [{ROTULOS[item.efetivo]}] {item.titulo} (enunciado {item.secao})")
        if item.problema:
            saida.append(f"      ! {item.problema}")
        if detalhado:
            saida += [f"      critério: {c}" for c in item.criterios]
            saida += [f"      evidência: {e}" for e in item.evidencias_esperadas]
    return saida


def montar_relatorio(itens, avisos, modo, cheio, vazio):
    """Gera o texto do relatório.

    Parametros:
        itens: lista de Item com estado efetivo.
        avisos: inconsistências de evidência.
        modo: 'resumo', 'faltando' ou 'tudo'.
        cheio, vazio: caracteres da barra.

    Retorno:
        Lista de linhas.
    """
    saida = ["PROGRESSO DO PROJETO (somente itens validados contam)", ""]
    saida += linha_resumo("Obrigatório (100% = todos validados)", resumir(itens, "obrigatorio"), cheio, vazio)
    saida += [""] + linha_resumo("Bônus TCP (percentual próprio)", resumir(itens, "bonus"), cheio, vazio)
    sem_percentual = [i for i in itens if i.grupo_percentual is None]
    ok = sum(1 for i in sem_percentual if i.efetivo == "validado")
    saida += ["", f"Checklist de processo/defesa (fora dos percentuais): {ok}/{len(sem_percentual)} validados"]
    if modo == "tudo":
        for grupo, titulo in (("obrigatorio", "OBRIGATÓRIOS"), ("bonus", "BÔNUS TCP"), ("checklist", "CHECKLIST")):
            saida += ["", titulo] + listar([i for i in itens if i.grupo == grupo], False)
    else:
        detalhado = modo == "faltando"
        faltam = [i for i in itens if i.grupo_percentual == "obrigatorio" and i.efetivo != "validado"]
        saida += ["", f"Faltam para 100% obrigatório: {len(faltam)} item(ns)"] + listar(faltam, detalhado)
        faltam_bonus = [i for i in itens if i.grupo_percentual == "bonus" and i.efetivo != "validado"]
        if faltam_bonus and detalhado:
            saida += ["", f"Faltam para 100% do bônus: {len(faltam_bonus)} item(ns)"] + listar(faltam_bonus, True)
        pendentes = [i for i in sem_percentual if i.efetivo != "validado"]
        if pendentes and detalhado:
            saida += ["", f"Checklist pendente: {len(pendentes)} item(ns)"] + listar(pendentes, True)
    if avisos:
        saida += ["", "INCONSISTÊNCIAS"] + [f"  ! {a}" for a in avisos]
    saida += ["", "Aviso: este percentual mede o checklist e NÃO é nota acadêmica."]
    return saida


def resumo_json(itens, avisos):
    """Estrutura serializável com percentuais, itens e inconsistências."""
    return {
        "obrigatorio": resumir(itens, "obrigatorio"),
        "bonus": resumir(itens, "bonus"),
        "itens": [{"id": i.id, "grupo": i.grupo, "conta_em": i.conta_em, "declarado": i.declarado,
                   "efetivo": i.efetivo, "problema": i.problema} for i in itens],
        "inconsistencias": avisos,
    }


def main():
    """Ponto de entrada. Retorna 0 em sucesso, 1 se --verificar achar inconsistência, 2 se os dados forem inválidos."""
    parser = argparse.ArgumentParser(description=__doc__)
    modo = parser.add_mutually_exclusive_group()
    modo.add_argument("--faltando", action="store_true", help="detalha critérios e evidências do que falta")
    modo.add_argument("--tudo", action="store_true", help="lista todos os itens")
    modo.add_argument("--json", action="store_true", help="saída em JSON")
    modo.add_argument("--verificar", action="store_true", help="só checa dados e evidências; sai com 1 se houver problema")
    parser.add_argument("--requisitos", type=Path, default=PASTA / "requisitos.json")
    parser.add_argument("--evidencias", type=Path, default=PASTA / "evidencias.md")
    args = parser.parse_args()
    for fluxo in (sys.stdout, sys.stderr):
        try:
            fluxo.reconfigure(encoding="utf-8", errors="replace")
        except (AttributeError, ValueError):
            pass
    try:
        itens = carregar_itens(args.requisitos)
    except ErroDeDados as erro:
        print(f"Dados inválidos: {erro}", file=sys.stderr)
        return 2
    avisos = aplicar_evidencias(itens, *ler_ancoras(args.evidencias))
    if args.json:
        print(json.dumps(resumo_json(itens, avisos), ensure_ascii=False, indent=2))
        return 0
    if args.verificar:
        print("\n".join(f"! {a}" for a in avisos) if avisos else f"OK: {len(itens)} itens consistentes.")
        return 1 if avisos else 0
    cheio, vazio = ("█", "░") if (sys.stdout.encoding or "").lower().startswith("utf") else ("#", "-")
    nome = "tudo" if args.tudo else "faltando" if args.faltando else "resumo"
    print("\n".join(montar_relatorio(itens, avisos, nome, cheio, vazio)))
    return 0


if __name__ == "__main__":
    sys.exit(main())
