"""Gravação segura de estados e evidências do acompanhamento (sem Streamlit).

Reutiliza as regras de tools/progresso.py: um item só pode ser `validado` se
evidencias.md tiver a âncora `## [ID] título` única e com conteúdo.
Cada gravação é atômica (temporário + os.replace), verificada antes de
substituir o destino e recusada se o arquivo mudou no disco desde a leitura.
"""

from dataclasses import replace
import hashlib
import json
import os
from pathlib import Path
import re

from progresso import ANCORA, ESTADOS, aplicar_evidencias, carregar_itens, ler_ancoras


class ErroDeGravacao(Exception):
    """Falha ao localizar ou gravar o dado; nada foi alterado em disco."""


class ErroDeValidacao(ErroDeGravacao):
    """A alteração violaria uma regra de validação do acompanhamento."""


class ConflitoDeArquivo(ErroDeGravacao):
    """O arquivo mudou no disco depois de ser lido; recarregue antes de gravar."""


def hash_arquivo(caminho):
    """Calcula o SHA-256 do conteúdo (arquivo ausente equivale a conteúdo vazio).

    Parametros:
        caminho: Path do arquivo.

    Retorno:
        Digest hexadecimal.
    """
    try:
        return hashlib.sha256(caminho.read_bytes()).hexdigest()
    except FileNotFoundError:
        return hashlib.sha256(b"").hexdigest()


def _ler(caminho):
    """Lê o arquivo como UTF-8 sem converter fim de linha; devolve (texto, hash)."""
    try:
        dados = caminho.read_bytes()
    except FileNotFoundError:
        dados = b""
    except OSError as erro:
        raise ErroDeGravacao(f"{caminho}: {erro}") from erro
    try:
        return dados.decode("utf-8"), hashlib.sha256(dados).hexdigest()
    except UnicodeDecodeError as erro:
        raise ErroDeGravacao(f"{caminho}: não está em UTF-8 ({erro})") from erro


def _sem_comentarios(texto):
    """Remove comentários HTML e espaços nas pontas, como ler_ancoras faz."""
    return re.sub(r"<!--.*?-->", "", texto, flags=re.S).strip()


def _buscar_item(itens, ident):
    """Devolve o Item de id `ident` ou levanta ErroDeGravacao."""
    for item in itens:
        if item.id == ident:
            return item
    raise ErroDeGravacao(f"{ident}: item inexistente em requisitos.json.")


def _conferir_hash(esperado, lido, nome):
    """Recusa a gravação se o hash lido pelo chamador não for o atual."""
    if esperado is not None and esperado != lido:
        raise ConflitoDeArquivo(f"{nome} mudou no disco; recarregue antes de gravar.")


def _gravar(destino, base, texto, verificar):
    """Grava `texto` em `destino` de forma atômica.

    O conteúdo vai para um temporário vizinho, é conferido por `verificar` e só
    então substitui o destino, se este ainda tiver o hash `base`.

    Parametros:
        destino: Path do arquivo final.
        base: hash do conteúdo que serviu de base à alteração.
        texto: novo conteúdo completo.
        verificar: função chamada com o Path do temporário; deve levantar
            ErroDeGravacao se o resultado não estiver correto.

    Excecoes:
        ErroDeGravacao: verificação falhou ou erro de E/S.
        ConflitoDeArquivo: o destino mudou desde a leitura.
    """
    temporario = destino.with_name(destino.name + ".tmp")
    try:
        temporario.write_bytes(texto.encode("utf-8"))
        verificar(temporario)
        if hash_arquivo(destino) != base:
            raise ConflitoDeArquivo(f"{destino.name} mudou no disco; recarregue antes de gravar.")
        os.replace(temporario, destino)
    except OSError as erro:
        raise ErroDeGravacao(f"{destino}: {erro}") from erro
    finally:
        temporario.unlink(missing_ok=True)


def motivo_sem_evidencia(item, conteudos, repetidos):
    """Diz por que o item não pode ser contado como validado, ou None se pode.

    Aplica a mesma regra de progresso.aplicar_evidencias a uma cópia do item.

    Parametros:
        item: Item de requisitos.
        conteudos, repetidos: resultado de progresso.ler_ancoras.

    Retorno:
        Texto do problema, ou None se a evidência é válida.
    """
    copia = replace(item, declarado="validado", problema="")
    aplicar_evidencias([copia], conteudos, repetidos)
    return copia.problema or None


def definir_estado(requisitos, evidencias, ident, novo_estado, hash_esperado=None):
    """Altera o estado de um item em requisitos.json, mudando só essa linha.

    Parametros:
        requisitos: Path de requisitos.json.
        evidencias: Path de evidencias.md.
        ident: id do item.
        novo_estado: um dos estados válidos.
        hash_esperado: hash de requisitos.json lido pela interface (opcional).

    Retorno:
        True se gravou, False se o estado já era o pedido.

    Excecoes:
        ErroDeValidacao: estado inválido, ou `validado` sem evidência válida.
        ConflitoDeArquivo: requisitos.json mudou desde a leitura.
        ErroDeGravacao: item inexistente, formato não suportado ou erro de E/S.
        ErroDeDados: requisitos.json fora do esquema (de progresso).
    """
    if novo_estado not in ESTADOS:
        raise ErroDeValidacao(f"estado desconhecido: {novo_estado!r}.")
    item = _buscar_item(carregar_itens(requisitos), ident)
    if novo_estado == "validado":
        problema = motivo_sem_evidencia(item, *ler_ancoras(evidencias))
        if problema:
            raise ErroDeValidacao(f"{ident} não pode ser validado: {problema}.")
    original, base = _ler(requisitos)
    _conferir_hash(hash_esperado, base, requisitos.name)
    if item.declarado == novo_estado:
        return False
    # Edição pontual da linha do item para preservar o formato do arquivo.
    padrao = re.compile(r'("id":\s*"' + re.escape(ident) + r'"[^\n]*?"estado":\s*")([a-z_]+)(")')
    if len(padrao.findall(original)) != 1:
        raise ErroDeGravacao(f"{ident}: linha do item fora do formato esperado (id e estado na mesma linha).")
    novo = padrao.sub(lambda m: m.group(1) + novo_estado + m.group(3), original, count=1)

    def verificar(temporario):
        esperado = json.loads(original)
        for dado in esperado["itens"]:
            if dado["id"] == ident:
                dado["estado"] = novo_estado
        try:
            valido = json.loads(temporario.read_text(encoding="utf-8")) == esperado
            carregar_itens(temporario)
        except (ValueError, OSError) as erro:
            raise ErroDeGravacao(f"resultado inválido: {erro}") from erro
        if not valido:
            raise ErroDeGravacao("a gravação alteraria mais do que o estado do item.")

    _gravar(requisitos, base, novo, verificar)
    return True


def _localizar_secao(linhas, ident):
    """Acha a seção `## [ident]` seguindo as regras de ler_ancoras.

    Retorno:
        Tupla (inicio, fim, ocorrencias): índice do cabeçalho, índice do próximo
        cabeçalho (ou fim do arquivo) e quantas âncoras do id existem.
    """
    em_bloco, inicio, fim, aberta, ocorrencias = False, None, len(linhas), False, 0
    for numero, linha in enumerate(linhas):
        if linha.lstrip().startswith("```"):
            em_bloco = not em_bloco
        elif not em_bloco and re.match(r"^#{1,2}\s", linha):
            if aberta:
                fim, aberta = numero, False
            achado = ANCORA.match(linha)
            if achado and achado.group(1) == ident:
                ocorrencias += 1
                if inicio is None:
                    inicio, aberta = numero, True
    return inicio, fim, ocorrencias


def salvar_evidencia(requisitos, evidencias, ident, texto, hash_esperado=None):
    """Cria ou atualiza a seção `## [ID] título` de evidencias.md.

    Só o corpo dessa seção muda; o restante do arquivo é preservado. O
    resultado é relido com progresso.ler_ancoras antes de substituir o arquivo.

    Parametros:
        requisitos: Path de requisitos.json (fornece o título do item).
        evidencias: Path de evidencias.md.
        ident: id do item.
        texto: corpo da evidência (Markdown).
        hash_esperado: hash de evidencias.md lido pela interface (opcional).

    Retorno:
        True se gravou, False se o corpo já era idêntico.

    Excecoes:
        ErroDeValidacao: texto vazio ou que quebraria a estrutura do arquivo.
        ConflitoDeArquivo: evidencias.md mudou desde a leitura.
        ErroDeGravacao: item inexistente, âncora duplicada ou erro de E/S.
    """
    item = _buscar_item(carregar_itens(requisitos), ident)
    corpo = texto.replace("\r\n", "\n").strip("\n")
    esperado = _sem_comentarios(corpo)
    if not esperado:
        raise ErroDeValidacao("a evidência não pode ficar vazia.")
    if sum(1 for linha in corpo.split("\n") if linha.lstrip().startswith("```")) % 2:
        # Um bloco aberto faria ler_ancoras ignorar todas as âncoras seguintes.
        raise ErroDeValidacao("bloco de código ``` sem fechamento.")
    original, base = _ler(evidencias)
    _conferir_hash(hash_esperado, base, evidencias.name)
    antes, repetidos_antes = ler_ancoras(evidencias)
    if antes.get(ident) == esperado and ident not in repetidos_antes:
        return False
    quebra = "\r\n" if "\r\n" in original else "\n"
    linhas = original.split(quebra)
    inicio, fim, ocorrencias = _localizar_secao(linhas, ident)
    if ocorrencias > 1:
        raise ErroDeGravacao(f"{ident}: âncora duplicada em {evidencias.name}; corrija à mão.")
    bloco = ["", *corpo.split("\n"), ""]
    if inicio is None:
        if linhas and linhas[-1] == "":
            linhas.pop()
        linhas += ["", f"## [{ident}] {item.titulo}", *bloco]
    else:
        linhas[inicio + 1:fim] = bloco

    def verificar(temporario):
        depois, repetidos = ler_ancoras(temporario)
        outros = {k: v for k, v in depois.items() if k != ident}
        if (depois.get(ident) != esperado or repetidos != repetidos_antes
                or outros != {k: v for k, v in antes.items() if k != ident}):
            raise ErroDeValidacao("o texto alteraria a estrutura de evidencias.md "
                                  "(cabeçalhos # ou ## dentro do texto).")

    _gravar(evidencias, base, quebra.join(linhas), verificar)
    return True
