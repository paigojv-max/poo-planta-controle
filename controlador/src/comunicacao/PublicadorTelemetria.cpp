/*
 * Implementa a publicação atômica da telemetria.
 */
#include "comunicacao/PublicadorTelemetria.hpp"

#include <utility>

#include "comunicacao/ConversorJson.hpp"
#include "comunicacao/EscritaAtomica.hpp"

PublicadorTelemetria::PublicadorTelemetria(std::filesystem::path caminho) : caminho_(std::move(caminho)) {}

void PublicadorTelemetria::publicar(const Telemetria& telemetria) const {
    escreverAtomicamente(caminho_, conversor_json::telemetria(telemetria).dump(2) + "\n");
}
