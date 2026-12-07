/*
 * Converte os modelos do controlador em JSON (e o estado persistido de
 * volta), concentrando os nomes de campos do contrato em um só lugar.
 * É compartilhado pelos publicadores e por ArmazenamentoEstado.
 * Não lê nem grava arquivos.
 */
#ifndef CONVERSOR_JSON_HPP
#define CONVERSOR_JSON_HPP

#include <nlohmann/json.hpp>

#include "modelos/Atuadores.hpp"
#include "modelos/ComandoAtuacao.hpp"
#include "modelos/EstadoControlador.hpp"
#include "modelos/Telemetria.hpp"

namespace conversor_json {

/** @retorno {"bomba": b, "aquecedor": a}. */
nlohmann::json atuadores(const Atuadores& atuadores);

/** @retorno Comando no formato do contrato da planta: versao, sessao, id e atuadores. */
nlohmann::json comandoPlanta(const ComandoAtuacao& comando);

/** @retorno Comando completo: id, atuadores, ciclo_emissao e estado (sem sessão). */
nlohmann::json comandoDetalhado(const ComandoAtuacao& comando);

/**
 * @resumo Monta a telemetria: os campos da aquisição de origem (versao, sessao,
 *         ciclo, timestamp, leituras, atuadores, ultimo_comando, erro_comando,
 *         motivo_seguro) mais alarmes, diagnostico, idade_s, prazo_obsolescencia_s,
 *         politica, comando_avaliado e comando_emitido (objetos ou null).
 * @parametro telemetria Telemetria a converter.
 * @retorno Documento JSON.
 */
nlohmann::json telemetria(const Telemetria& telemetria);

/** @retorno Estado persistido: versao, sessao, ultimo_ciclo e comando (ou null). */
nlohmann::json estado(const EstadoControlador& estado);

/**
 * @resumo Reconstrói o estado persistido.
 * @parametro documento JSON gerado por estado().
 * @retorno Estado do controlador.
 * @excecao ErroControlador (Estado) se faltar campo, houver tipo errado ou valor inconsistente.
 */
EstadoControlador estadoDeJson(const nlohmann::json& documento);

}  // namespace conversor_json

#endif
