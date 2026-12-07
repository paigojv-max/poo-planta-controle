/*
 * Implementa a conversão e a classificação do diagnóstico de aquisição.
 */
#include "monitoramento/DiagnosticoAquisicao.hpp"

std::string textoDiagnostico(DiagnosticoAquisicao diagnostico) {
    switch (diagnostico) {
        case DiagnosticoAquisicao::Ok:
            return "ok";
        case DiagnosticoAquisicao::Obsoleta:
            return "obsoleta";
        case DiagnosticoAquisicao::Ausente:
            return "ausente";
        case DiagnosticoAquisicao::Invalida:
            break;
    }
    return "invalida";
}

DiagnosticoAquisicao diagnosticoDeFalha(const ErroControlador& erro) {
    return erro.categoria() == CategoriaErro::Ausente ? DiagnosticoAquisicao::Ausente
                                                      : DiagnosticoAquisicao::Invalida;
}
