/*
 * Implementa a leitura da hora do sistema.
 */
#include "tempo/RelogioSistema.hpp"

#include <chrono>

std::int64_t RelogioSistema::agoraEpoch() const {
    const auto agora = std::chrono::system_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::seconds>(agora).count();
}
