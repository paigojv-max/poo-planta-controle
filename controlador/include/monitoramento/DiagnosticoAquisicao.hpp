/*
 * Classifica a situação da aquisição para o operador:
 * ok (válida e recente), obsoleta (válida, mas acima do prazo), ausente
 * (planta.json não existe) ou invalida (malformada ou fora do contrato).
 * Não decide o que fazer com a aquisição.
 */
#ifndef DIAGNOSTICO_AQUISICAO_HPP
#define DIAGNOSTICO_AQUISICAO_HPP

#include <string>

#include "erros/ErroControlador.hpp"

enum class DiagnosticoAquisicao { Ok, Obsoleta, Ausente, Invalida };

/**
 * @resumo Converte o diagnóstico para o texto usado na telemetria e na CLI.
 * @parametro diagnostico Valor a converter.
 * @retorno "ok", "obsoleta", "ausente" ou "invalida".
 */
std::string textoDiagnostico(DiagnosticoAquisicao diagnostico);

/**
 * @resumo Classifica uma falha de leitura ou validação.
 * @parametro erro Erro lançado por LeitorPlanta ou ValidadorAquisicao.
 * @retorno Ausente para CategoriaErro::Ausente; Invalida nos demais casos.
 */
DiagnosticoAquisicao diagnosticoDeFalha(const ErroControlador& erro);

#endif
