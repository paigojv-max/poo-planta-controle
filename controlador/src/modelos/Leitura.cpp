/*
 * Implementa o armazenamento e a consulta dos campos de uma leitura.
 */
#include "modelos/Leitura.hpp"

#include <utility>

Leitura::Leitura(std::string tag, std::string tipo, double valor, std::string unidade, std::string status)
    : tag_(std::move(tag)),
      tipo_(std::move(tipo)),
      valor_(valor),
      unidade_(std::move(unidade)),
      status_(std::move(status)) {}

const std::string& Leitura::tag() const noexcept { return tag_; }
const std::string& Leitura::tipo() const noexcept { return tipo_; }
double Leitura::valor() const noexcept { return valor_; }
const std::string& Leitura::unidade() const noexcept { return unidade_; }
const std::string& Leitura::status() const noexcept { return status_; }
