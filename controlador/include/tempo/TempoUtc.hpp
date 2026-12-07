/*
 * Converte timestamps do contrato (AAAA-MM-DDTHH:MM:SSZ, UTC) em segundos
 * desde a época Unix, com validação estrita do formato e do calendário.
 * Não lê o relógio nem decide se um dado é antigo.
 */
#ifndef TEMPO_UTC_HPP
#define TEMPO_UTC_HPP

#include <cstdint>
#include <string>

namespace tempo_utc {

/**
 * @resumo Interpreta um timestamp UTC no formato do contrato.
 * @parametro texto Exatamente `AAAA-MM-DDTHH:MM:SSZ`, sem fuso ou fração.
 * @retorno Segundos desde 1970-01-01T00:00:00Z.
 * @excecao ErroControlador (Invalida) se o formato ou a data forem inválidos
 *          (mês 13, 30 de fevereiro, hora 24 etc.).
 */
std::int64_t analisar(const std::string& texto);

}  // namespace tempo_utc

#endif
