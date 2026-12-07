# Registro de uso de IA da equipe

O código inicial fornecido pelo docente é identificado pelo primeiro commit.
Registre abaixo o uso de IA nas alterações da equipe; se não houve, registre isso.

| Data e ferramenta | Pedido | Aceito | Rejeitado | Justificativa técnica e validação |
|---|---|---|---|---|
| 2026-12-06, Claude Code (Opus 5.5) | feat/controlador-aquisicao: implementar LeitorPlanta, ValidadorAquisicao, modelos de aquisição, Relogio/RelogioSistema, TempoUtc, prazo de obsolescência e testes autorais | Validação estrita do contrato v1 (versao não booleana, unidades %/C, faixa [0,100], status operando, timestamp UTC com calendário), categorias de erro (Ausente/Invalida), nlohmann/json vendorizada com -isystem, prazo de 10 s, auxiliar de teste `tests/cpp/ajuda_teste.hpp` | Expressões regulares para o timestamp (parser manual é mais simples de testar); aceitar `status` diferente de `operando` reaproveitando valor (contrato proíbe) | `make test ETAPA=00` PASSOU com 7 executáveis autorais C++; `make cobertura` PASSOU numa cópia em disco Linux (em /mnt/c dois testes originais da planta estouram 10 s mesmo sem alterações, ver README 9.3) |
