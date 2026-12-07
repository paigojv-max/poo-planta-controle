/*
 * Implementa Relogio utilizando o relógio do sistema operacional em UTC.
 * Não é utilizada nos testes de regra, que devem usar um relógio controlado.
 */
#ifndef RELOGIO_SISTEMA_HPP
#define RELOGIO_SISTEMA_HPP

#include "tempo/Relogio.hpp"

class RelogioSistema : public Relogio {
public:
    /**
     * @resumo Lê a hora real do sistema.
     * @retorno Segundos desde a época Unix (UTC).
     */
    std::int64_t agoraEpoch() const override;
};

#endif
