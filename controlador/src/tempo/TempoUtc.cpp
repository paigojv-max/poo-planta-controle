/*
 * Implementa a validação e a conversão de timestamps UTC.
 */
#include "tempo/TempoUtc.hpp"

#include <cstddef>

#include "erros/ErroControlador.hpp"

namespace tempo_utc {
namespace {

bool bissexto(int ano) {
    return (ano % 4 == 0 && ano % 100 != 0) || ano % 400 == 0;
}

int diasNoMes(int ano, int mes) {
    static const int dias[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    return (mes == 2 && bissexto(ano)) ? 29 : dias[mes - 1];
}

// Lê `quantidade` dígitos a partir de `inicio`; falha se houver outro caractere.
int digitos(const std::string& texto, std::size_t inicio, std::size_t quantidade) {
    int valor = 0;
    for (std::size_t i = inicio; i < inicio + quantidade; ++i) {
        if (texto[i] < '0' || texto[i] > '9') {
            throw ErroControlador("timestamp invalido: " + texto);
        }
        valor = valor * 10 + (texto[i] - '0');
    }
    return valor;
}

// Dias entre 1970-01-01 e a data civil (algoritmo de Howard Hinnant).
std::int64_t diasDesdeEpoca(int ano, int mes, int dia) {
    const int a = mes <= 2 ? ano - 1 : ano;
    const int era = (a >= 0 ? a : a - 399) / 400;
    const int anoDaEra = a - era * 400;
    const int diaDoAno = (153 * (mes + (mes > 2 ? -3 : 9)) + 2) / 5 + dia - 1;
    const int diaDaEra = anoDaEra * 365 + anoDaEra / 4 - anoDaEra / 100 + diaDoAno;
    return static_cast<std::int64_t>(era) * 146097 + diaDaEra - 719468;
}

}  // namespace

std::int64_t analisar(const std::string& texto) {
    const bool formatoOk = texto.size() == 20 && texto[4] == '-' && texto[7] == '-' &&
                           texto[10] == 'T' && texto[13] == ':' && texto[16] == ':' &&
                           texto[19] == 'Z';
    if (!formatoOk) {
        throw ErroControlador("timestamp invalido (esperado AAAA-MM-DDTHH:MM:SSZ): " + texto);
    }
    const int ano = digitos(texto, 0, 4);
    const int mes = digitos(texto, 5, 2);
    const int dia = digitos(texto, 8, 2);
    const int hora = digitos(texto, 11, 2);
    const int minuto = digitos(texto, 14, 2);
    const int segundo = digitos(texto, 17, 2);
    if (mes < 1 || mes > 12 || dia < 1 || dia > diasNoMes(ano, mes) || hora > 23 ||
        minuto > 59 || segundo > 59) {
        throw ErroControlador("timestamp fora do calendario: " + texto);
    }
    return diasDesdeEpoca(ano, mes, dia) * 86400 + hora * 3600 + minuto * 60 + segundo;
}

}  // namespace tempo_utc
