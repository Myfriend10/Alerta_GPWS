# GPWS Educational Simulator

Simulador educacional, escrito em C99, de uma lógica simplificada de alerta de
proximidade do solo. O projeto foi criado para portfólio e para demonstrar testes
unitários, análise de limites e cobertura estrutural MC/DC sem hardware dedicado.

> Este software não é certificado e não deve ser utilizado em aeronaves.

## Características

- sem alocação dinâmica e sem recursão no código de produção;
- inteiros persistentes com largura definida;
- buffer circular estático de altitude;
- validação de sensores, inclusive `NaN` e infinito;
- contadores com saturação;
- estados STANDBY, WARNING, CRITICAL e FAULT;
- testes executáveis no computador, sem placa ou sensor físico;
- alvos para GCC/gcov e Testwell CTC++.

Os requisitos verificáveis estão em [docs/REQUIREMENTS.md](docs/REQUIREMENTS.md)
e os pares de independência em [docs/MCDC_MATRIX.md](docs/MCDC_MATRIX.md).

## Estrutura

```text
include/gpws.h          interface e limites do simulador
src/gpws.c              unidade de produção
src/main.c              cenários demonstrativos
tests/test_gpws.c        casos unitários e MC/DC
tests/unity/             test harness C minimalista inspirado no Unity
docs/                    requisitos e matriz MC/DC
```

O harness incluído não é a distribuição oficial do Unity. Ele é propositalmente
pequeno e suficiente para este exemplo.

## Compilação e testes

Requisitos: GCC (ou compilador C99 compatível), GNU Make e gcov.

```sh
make
make run
make test
make sanitize
make coverage
```

`make coverage` mostra cobertura de linhas e ramos de `src/gpws.c`. Uma execução
local validada em 12 de agosto de 2026 obteve 100% de 186 linhas e 100% de 108
ramos, com todos os ramos tomados ao menos uma vez. gcov não comprova MC/DC;
essa medida deve ser confirmada pelo Testwell CTC++.

## Testwell CTC++

Com o Testwell CTC++ 10.x instalado, licenciado e disponível no `PATH`:

```sh
make ctc
```

O alvo:

1. instrumenta em modo multicondition (`ctc -i m`);
2. executa a suíte instrumentada;
3. gera `build/ctc/html/index.html` com MC/DC, decisão, statements e funções;
4. restringe o relatório ao código de produção `src/gpws.c`.

O ambiente atual não possui a ferramenta/licença Testwell, portanto o comando foi
preparado, mas o percentual MC/DC final somente pode ser declarado depois que o
relatório real for gerado e revisado.

## Escopo de segurança

O projeto é inspirado em práticas encontradas em software embarcado crítico, mas
não alega conformidade ou certificação DO-178C, DO-254, IEC 61508 ou equivalente.
Cobertura estrutural é uma evidência importante, mas não substitui requisitos de
sistema, independência, rastreabilidade completa, verificação no alvo e processo de
certificação.
