<div align="center">

# C Projects — `Bininspect`

**Analisador binário em C17 com memória constante $O(1)$, detecção de magic bytes, entropia de Shannon, CRC-32 / FNV-1a-64 e extração de strings.**

![C17](https://img.shields.io/badge/C-17-00599C?logo=c&logoColor=white)
![Zero Warnings](https://img.shields.io/badge/Flags--Wall%20-Wextra%20-Wpedantic%20-Werror-2ea44f)
![Sanitizers](https://img.shields.io/badge/Sanitizers-ASan%20%2B%20UBSan-blueviolet)
[![C CI](https://github.com/yan-vinicius-pimenta-silva/c-projects/actions/workflows/ci.yml/badge.svg)](https://github.com/yan-vinicius-pimenta-silva/c-projects/actions/workflows/ci.yml)
![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)

</div>

---

## O que o projeto demonstra

O destaque do repositório é o **`bininspect`**, uma biblioteca e CLI em **C17 puro** (zero dependências externas além da `libc`/`libm`) projetada para inspecionar arquivos binários e fluxos `stdin` de qualquer tamanho com **uso de memória constante ($O(1)$)**:

| Capacidade | Detalhe técnico |
| --- | --- |
| **Leitura em streaming** | Processa blocos de `8 KiB` com guarda explícita contra overflow de `uintmax_t` (`EOVERFLOW`) |
| **Detecção de assinaturas** | Identifica `PNG`, `JPEG`, `GIF`, `WebP`, `ELF32/ELF64` (LE/BE), `Mach-O`, `PE/DOS`, `PDF`, `ZIP`, `gzip`, `SQLite3`, `WASM` e `ASCII text` |
| **Análise estatística** | Histograma de 256 posições, bytes distintos, proporção ASCII imprimível e entropia de Shannon (`0.000`–`8.000 bits/byte`) |
| **Checksums em streaming** | Calcula `CRC-32` (IEEE 802.3, vetor padrão verificado) e `FNV-1a-64` em uma única passagem |
| **Modos de saída** | Relatório legível com preview hex + ASCII, saída estruturada `--json` e extrator `--strings [MIN_LEN]` com offset |
| **Qualidade & memória** | Compilação limpa com `-Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion` e verificação contínua com **ASan + UBSan** |

---

## Arquitetura

```text
c-projects/
├── include/bininspect.h       # API pública da biblioteca de análise em streaming
├── src/
│   ├── bininspect.c           # Motor O(1): histograma, entropia, CRC-32, FNV-1a-64, magic bytes
│   └── main.c                 # CLI (--json, --strings, --help, --version)
├── tests/
│   ├── test_bininspect.c      # Suíte unitária em C (vetores CRC-32, entropia, chunks, assinaturas)
│   └── test_cli.sh            # Testes de integração CLI (stdin, JSON válido, strings, erros)
├── learning/                  # Exercícios de fundamentos, Beecrowd e faculdade organizados
├── .github/workflows/ci.yml   # Pipeline GCC + Clang + ASan/UBSan
└── Makefile
```

---

## Início rápido

Requer um compilador C17 (`gcc` ou `clang`) e `make`.

```sh
make check
make sanitize
printf 'ABAB' | ./build/bininspect -
printf 'ABAB' | ./build/bininspect --json -
./build/bininspect --strings 6 ./build/bininspect
```

### Exemplo de saída

```text
Size: 4 bytes
Signature: ASCII text
Classification: text
Distinct bytes: 2 / 256
Entropy: 1.000 bits/byte
Printable ASCII: 100.0%
CRC-32: 0x0042e712
FNV-1a-64: 0x93a6aa8ba5931249
First 4 bytes: 41 42 41 42  |ABAB|
```

```json
{
  "input": "-",
  "sizeBytes": 4,
  "signature": "ASCII text",
  "classification": "text",
  "distinctBytes": 2,
  "entropyBitsPerByte": 1.000000,
  "printableAsciiRatio": 1.000000,
  "crc32": "0x0042e712",
  "fnv1a64": "0x93a6aa8ba5931249",
  "previewHex": "41424142"
}
```

---

## Testes e sanitizers

```sh
make test      # Executa a suíte unitária em C (tests/test_bininspect.c)
make check     # Compila, roda testes unitários e valida a CLI (tests/test_cli.sh)
make sanitize  # Recompila com -fsanitize=address,undefined e valida biblioteca + CLI
```

---

## Arquivo de estudos em C

Os exercícios introdutórios, soluções de [Beecrowd](learning/beecrowd) e atividades acadêmicas permanecem organizados em [learning/](learning), separados da biblioteca e CLI principais.
