#include "ajuda_teste.hpp"
#include "tempo/TempoUtc.hpp"

int main() {
    return executar("TempoUtc, conversao, calendario e formato", [] {
        // Caso comum: época Unix e data conhecida (2026-10-21T18:00:00Z = 1792605600).
        verificar(tempo_utc::analisar("1970-01-01T00:00:00Z") == 0, "epoca deve ser 0");
        verificar(tempo_utc::analisar("2026-10-21T18:00:00Z") == 1792605600, "data conhecida incorreta");
        // Fronteiras: fim de dia, ano bissexto e 29/02.
        verificar(tempo_utc::analisar("1970-01-01T23:59:59Z") == 86399, "ultimo segundo do dia");
        verificar(tempo_utc::analisar("2024-02-29T00:00:00Z") == 1709164800, "29/02 bissexto aceito");
        verificar(tempo_utc::analisar("2000-02-29T00:00:00Z") == 951782400, "ano 2000 e bissexto");
        // Falhas: formato e calendário.
        for (const char* ruim : {"", "2026-10-21 18:00:00Z", "2026-10-21T18:00:00", "2026-10-21T18:00:00+00:00",
                                 "2026-13-01T00:00:00Z", "2026-00-10T00:00:00Z", "2023-02-29T00:00:00Z",
                                 "1900-02-29T00:00:00Z", "2026-04-31T00:00:00Z", "2026-10-21T24:00:00Z",
                                 "2026-10-21T18:60:00Z", "2026-10-21T18:00:60Z", "2026-1O-21T18:00:00Z"}) {
            esperarErro([&] { tempo_utc::analisar(ruim); }, CategoriaErro::Invalida,
                        std::string("timestamp deve ser recusado: ") + ruim);
        }
    });
}
