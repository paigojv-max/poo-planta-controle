/*
 * Implementa as regras de alarme e o diagnóstico de obsolescência.
 */
#include "monitoramento/AnalisadorAlarmes.hpp"

AnalisadorAlarmes::AnalisadorAlarmes(const ConfiguracaoControle& configuracao, const Relogio& relogio)
    : configuracao_(configuracao), relogio_(relogio) {}

std::int64_t AnalisadorAlarmes::idadeSegundos(const DadosPlanta& dados) const {
    return relogio_.agoraEpoch() - dados.instanteEpoch();
}

DiagnosticoAquisicao AnalisadorAlarmes::diagnosticar(const DadosPlanta& dados) const {
    return configuracao_.obsoleta(idadeSegundos(dados)) ? DiagnosticoAquisicao::Obsoleta
                                                         : DiagnosticoAquisicao::Ok;
}

std::vector<Alarme> AnalisadorAlarmes::analisar(const DadosPlanta& dados) const {
    const LimitesAlarme& limites = configuracao_.limitesAlarme();
    const double nivel = dados.leituraPorTipo("nivel").valor();
    const double temperatura = dados.leituraPorTipo("temperatura").valor();
    std::vector<Alarme> alarmes;
    // Fronteira: valores iguais ao limite não disparam o alarme.
    if (nivel < limites.nivelBaixo) {
        alarmes.emplace_back("NIVEL_BAIXO", "Nivel abaixo da faixa definida", "aviso");
    }
    if (nivel > limites.nivelAlto) {
        alarmes.emplace_back("NIVEL_ALTO", "Nivel acima da faixa definida (risco de transbordar)", "critico");
    }
    if (temperatura > limites.temperaturaAlta) {
        alarmes.emplace_back("TEMPERATURA_ALTA", "Temperatura acima do limite definido", "critico");
    }
    if (diagnosticar(dados) == DiagnosticoAquisicao::Obsoleta) {
        alarmes.emplace_back("AQUISICAO_OBSOLETA", "Aquisicao mais antiga que o prazo de obsolescencia", "aviso");
    }
    return alarmes;
}
