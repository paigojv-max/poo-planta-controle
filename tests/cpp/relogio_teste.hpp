// Relógio controlado para os testes de regra (substitui RelogioSistema).
#ifndef RELOGIO_TESTE_HPP
#define RELOGIO_TESTE_HPP

#include <cstdint>

#include "tempo/Relogio.hpp"

class RelogioFixo : public Relogio {
public:
    explicit RelogioFixo(std::int64_t agora) : agora_(agora) {}
    std::int64_t agoraEpoch() const override { return agora_; }
    void ajustar(std::int64_t agora) { agora_ = agora; }

private:
    std::int64_t agora_;
};

#endif
