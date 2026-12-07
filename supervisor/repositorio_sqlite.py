"""Implementação SQLite do repositório de histórico.

RepositorioHistoricoSqlite cumpre RepositorioHistorico com restrição de
unicidade em (sessão, ciclo), de modo que atualizar a tela ou reler o mesmo
snapshot não duplique registros. Não deduplica por timestamp, pois vários
ciclos podem compartilhar o mesmo segundo. Não apresenta nem exporta dados.
"""
