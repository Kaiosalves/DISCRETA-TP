# CCO Explorer — BCC102 (Matemática Discreta II)

Implementação em **C (padrão C11)** para leitura, validação e análise matemática discreta de modelos tridimensionais de árvores vasculares geradas pelo método *Constrained Constructive Optimization* (CCO), em formato VTK ASCII (`DATASET POLYDATA`).

## Linguagem, compilador e dependências

- **Linguagem:** C11 (`-std=c11 -Wall -Wextra -O2`)
- **Compilador testado:** `gcc`
- **Dependências:** apenas biblioteca padrão C (`stdio.h`, `stdlib.h`, `string.h`, `errno.h`, `sys/stat.h`) e biblioteca matemática padrão (`math.h`, linkada com `-lm`). Não utiliza bibliotecas externas nem TADs de Estruturas de Dados I.

## Trilha eletiva selecionada (Módulo B — Parte B1)

- **Trilha 1 (recomendada): Algoritmo de Euclides e Teorema Chinês do Resto (TCR)**
  - Sistema analisado: $i \equiv 1 \pmod 4$ e $i \equiv 2 \pmod 5$.
  - Verificação $\operatorname{mdc}(4, 5) = 1$ pelo algoritmo de Euclides e redução equivalente a $i \equiv 17 \pmod{20}$, aplicada aos modelos `tree3D_Nterm128.vtk` e `tree3D_Nterm512.vtk`.

## Estrutura do projeto

```text
.
├── Makefile
├── README.md
├── CONTRIBUICOES.md         # Registro de contribuições dos integrantes
├── src/
│   ├── vtk.h / vtk.c        # Leitura VTK, geometria 3D (A1-A2) e validação topológica (A3-A4)
│   ├── modulos.h            # Estruturas e protótipos dos módulos A, B, C e D
│   ├── modulo_a.c           # Tabela consolidada dos 6 modelos e CSV de segmentos (Nterm128)
│   ├── modulo_b.c           # Partição mod 7 (B0), casa dos pombos e Trilha 1 TCR (B1)
│   ├── modulo_c.c           # Contagem (C1), inclusão-exclusão 3D e recorrências (C2)
│   ├── modulo_d.c           # Relação pai-filho, matriz 32x32, fecho R+, ordem parcial e equivalência
│   └── main.c               # Interface CLI integradora (Módulo E)
├── tests/
│   └── test_cco_explorer.c  # Verificação automatizada dos testes de aceitação T1-T7
├── resultados/              # Saídas em CSV e TXT geradas pelo programa e pelos testes
└── relatorio/
    ├── main.tex
    ├── setup.tex
    ├── refs.bib
    └── relatorio_cco_explorer.pdf
```

## Compilação, execução e testes

Os modelos VTK originais devem estar em um diretório informado via `--entrada` (por padrão, `dados_modelos3D`). O programa não depende de caminhos absolutos.

### 1. Compilar
```bash
make
```

### 2. Executar análise completa dos seis modelos (Módulos A, B, C, D)
```bash
./cco_explorer --entrada dados_modelos3D --todos --saida resultados
```
(Equivalente a `make run`.)

### 3. Gerar o Resumo Matemático para um modelo específico
```bash
./cco_explorer --entrada dados_modelos3D --modelo tree3D_Nterm016.vtk
./cco_explorer --entrada dados_modelos3D --modelo tree3D_Nterm128.vtk
```

### 4. Executar os testes mínimos de aceitação (T1–T7)
```bash
make test
```
Ou informando outro diretório de entrada:
```bash
./test_cco_explorer /caminho/para/dados_modelos3D
```

## Saídas geradas em `resultados/`

- `tabela_seis_modelos.csv` — tabela consolidada dos 6 modelos (Módulo A)
- `segmentos_Nterm128.csv` — atributos 3D (`id, u, v, raio, comprimento_3d, mx, my, mz`) dos 255 segmentos de `tree3D_Nterm128.vtk` (Módulo A)
- `modulo_b_classes_mod7.csv` — frequências e médias geométricas de $C_0, \dots, C_6$ em `Nterm128` (Módulo B0)
- `modulo_b_trilha1_crt.txt` — validação B0, casa dos pombos e resultados da Trilha 1 (TCR) em `Nterm128` e `Nterm512` (Módulo B)
- `modulo_c_recorrencias.csv` — confronto numérico para $k=0,\dots,5$ de $e_k$, $B_k$, $T$ e $|V|$ (Módulo C2)
- `modulo_c_combinatoria_recorrencias.txt` — contagens combinatórias, inclusão–exclusão 3D e recorrências (Módulo C)
- `modulo_d_pares_R_Nterm016.csv` — 31 pares ordenados de $\mathcal{R}$ em `Nterm016` (Módulo D)
- `modulo_d_matriz_A_Nterm016.csv` — matriz booleana $32 \times 32$ de $\mathcal{R}$ em `Nterm016` (Módulo D)
- `modulo_d_analise_Nterm016.txt` — propriedades de $\mathcal{R}$, função $p$, fecho $\mathcal{R}^+$, ordem parcial $\preceq$ e equivalência modular (Módulo D)
- `resumo_Nterm016.txt` e `resumo_Nterm128.txt` — resumos matemáticos no formato da Seção 8.2 (Módulo E)
- `testes_aceitacao.txt` — saída da bateria de testes T1–T7
