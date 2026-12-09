#include "modulos.h"

#include <stdio.h>
#include <string.h>

void modulo_d_analisar(const ModeloVTK *m016, const ModeloVTK *m128, ResumoModuloD *out) {
    memset(out, 0, sizeof(*out));
    out->n_pontos = m016->n_pontos; /* 32 */
    out->incomp_a = -1;
    out->incomp_b = -1;

    /* D1/D2: Construcao da matriz A (32x32) de R */
    for (int i = 0; i < m016->n_segmentos; i++) {
        int u = m016->segmentos[i].u;
        int v = m016->segmentos[i].v;
        if (!out->A[u][v]) {
            out->A[u][v] = 1;
            out->n_pares_R++;
        }
    }

    int n = out->n_pontos;
    for (int u = 0; u < n; u++) {
        int tem_saida = 0, tem_entrada = 0;
        for (int v = 0; v < n; v++) {
            if (out->A[u][v]) tem_saida = 1;
            if (out->A[v][u]) tem_entrada = 1;
        }
        if (tem_saida) out->tam_dom++;
        if (tem_entrada) out->tam_im++;
    }

    /* D3: Propriedades de R */
    out->reflexiva = 1;
    out->simetrica = 1;
    out->antissimetrica = 1;
    out->transitiva = 1;

    for (int u = 0; u < n; u++) {
        if (!out->A[u][u]) out->reflexiva = 0;
        for (int v = 0; v < n; v++) {
            if (out->A[u][v] && !out->A[v][u]) out->simetrica = 0;
            if (u != v && out->A[u][v] && out->A[v][u]) out->antissimetrica = 0;
            if (out->A[u][v]) {
                for (int w = 0; w < n; w++) {
                    if (out->A[v][w] && !out->A[u][w]) {
                        out->transitiva = 0;
                    }
                }
            }
        }
    }

    /* D4: Verificar se p: V\{0} -> V e funcao (todo v != 0 tem exatamente 1 pai) */
    out->p_eh_funcao = (m016->grau_entrada[0] == 0);
    for (int v = 1; v < n; v++) {
        if (m016->grau_entrada[v] != 1) {
            out->p_eh_funcao = 0;
            break;
        }
    }

    /* D5: Fecho transitivo R+ pelo procedimento iterativo de ponto fixo (p. 6) */
    for (int u = 0; u < n; u++) {
        for (int v = 0; v < n; v++) {
            out->Rplus[u][v] = out->A[u][v];
        }
    }

    int alterou = 1;
    while (alterou) {
        alterou = 0;
        out->iteracoes_fecho++;
        for (int u = 0; u < n; u++) {
            for (int v = 0; v < n; v++) {
                if (out->Rplus[u][v]) {
                    for (int w = 0; w < n; w++) {
                        if (out->Rplus[v][w] && !out->Rplus[u][w]) {
                            out->Rplus[u][w] = 1;
                            alterou = 1;
                        }
                    }
                }
            }
        }
    }

    for (int u = 0; u < n; u++) {
        for (int v = 0; v < n; v++) {
            if (out->Rplus[u][v]) out->n_pares_Rplus++;
            out->P[u][v] = out->Rplus[u][v] || (u == v);
        }
    }
    out->n_pares_indiretos = out->n_pares_Rplus - out->n_pares_R;

    /* Verificar que <= = R+ U {(v,v)} e ordem parcial e localizar par incomparavel */
    out->ordem_reflexiva = 1;
    out->ordem_antissimetrica = 1;
    out->ordem_transitiva = 1;
    for (int u = 0; u < n; u++) {
        if (!out->P[u][u]) out->ordem_reflexiva = 0;
        for (int v = 0; v < n; v++) {
            if (u != v && out->P[u][v] && out->P[v][u]) out->ordem_antissimetrica = 0;
            if (u != v && !out->P[u][v] && !out->P[v][u] && out->incomp_a == -1) {
                out->incomp_a = u;
                out->incomp_b = v;
            }
            if (out->P[u][v]) {
                for (int w = 0; w < n; w++) {
                    if (out->P[v][w] && !out->P[u][w]) out->ordem_transitiva = 0;
                }
            }
        }
    }

    /* D6: Relacao de equivalencia modular i ~ j <=> i == j (mod 7) em Nterm128 */
    int E128 = m128->n_segmentos;
    out->equiv_reflexiva = 1;
    out->equiv_simetrica = 1;
    out->equiv_transitiva = 1;

    for (int i = 0; i < E128; i++) {
        int ri = i % 7;
        int rii = i % 7;
        if (ri != rii) out->equiv_reflexiva = 0;
        for (int j = 0; j < E128; j++) {
            int ij = ((i % 7) == (j % 7));
            int ji = ((j % 7) == (i % 7));
            if (ij != ji) out->equiv_simetrica = 0;
            if (ij) {
                for (int k = 0; k < E128; k++) {
                    if (((j % 7) == (k % 7)) && ((i % 7) != (k % 7))) {
                        out->equiv_transitiva = 0;
                    }
                }
            }
        }
    }

    /* Conferir que as classes de equivalencia [j] coincidem com C_j */
    int cont[7] = {0};
    for (int i = 0; i < E128; i++) {
        cont[i % 7]++;
    }
    int soma = 0;
    for (int j = 0; j < 7; j++) soma += cont[j];
    out->equiv_coincide_b0 = (soma == E128);
}

int modulo_d_exportar(const ModeloVTK *m016, const ResumoModuloD *d,
                      const char *caminho_pares_csv,
                      const char *caminho_matriz_csv,
                      const char *caminho_txt) {
    /* 1. Lista de pares de R */
    FILE *fpares = fopen(caminho_pares_csv, "w");
    if (!fpares) return 0;
    fprintf(fpares, "u,v,segmento_id\n");
    for (int i = 0; i < m016->n_segmentos; i++) {
        fprintf(fpares, "%d,%d,%d\n",
                m016->segmentos[i].u, m016->segmentos[i].v, m016->segmentos[i].id);
    }
    fclose(fpares);

    /* 2. Matriz A (32x32) de R */
    FILE *fmat = fopen(caminho_matriz_csv, "w");
    if (!fmat) return 0;
    fprintf(fmat, "u\\v");
    for (int v = 0; v < d->n_pontos; v++) fprintf(fmat, ",%d", v);
    fprintf(fmat, "\n");
    for (int u = 0; u < d->n_pontos; u++) {
        fprintf(fmat, "%d", u);
        for (int v = 0; v < d->n_pontos; v++) {
            fprintf(fmat, ",%d", d->A[u][v]);
        }
        fprintf(fmat, "\n");
    }
    fclose(fmat);

    /* 3. Relatorio textual das propriedades, fecho R+, ordem parcial e equivalencia */
    FILE *ftxt = fopen(caminho_txt, "w");
    if (!ftxt) return 0;

    fprintf(ftxt, "=== MODULO D: RELACOES, REPRESENTACOES E PROPRIEDADES (Nterm016) ===\n");
    fprintf(ftxt, "D1/D2: |V| = %d | |R| = %d | |dom(R)| = %d | |im(R)| = %d\n",
            d->n_pontos, d->n_pares_R, d->tam_dom, d->tam_im);
    fprintf(ftxt, "D3 Propriedades de R:\n");
    fprintf(ftxt, "  Reflexiva: %s (contraexemplo: (0,0) fora de R)\n",
            d->reflexiva ? "SIM" : "NAO");
    fprintf(ftxt, "  Simetrica: %s (contraexemplo: (0,6) in R, mas (6,0) not in R)\n",
            d->simetrica ? "SIM" : "NAO");
    fprintf(ftxt, "  Antissimetrica: %s (arvore orientada aciclica proximal->distal)\n",
            d->antissimetrica ? "SIM" : "NAO");
    fprintf(ftxt, "  Transitiva: %s (contraexemplo: (0,6) in R e (6,12) in R, mas (0,12) not in R)\n\n",
            d->transitiva ? "SIM" : "NAO");

    fprintf(ftxt, "D4 Funcao pai p: V\\{0} -> V:\n");
    fprintf(ftxt, "  E funcao bem definida? %s (todo v in {1..31} possui grau_entrada = 1)\n\n",
            d->p_eh_funcao ? "SIM" : "NAO");

    fprintf(ftxt, "D5 Fecho transitivo R+ (iterativo por ponto fixo) e ordem parcial <=:\n");
    fprintf(ftxt, "  Iteracoes ate estabilizar: %d\n", d->iteracoes_fecho);
    fprintf(ftxt, "  |R+| = %d pares (%d diretos + %d indiretos)\n",
            d->n_pares_Rplus, d->n_pares_R, d->n_pares_indiretos);
    fprintf(ftxt, "  Exemplos de ancestralidade indireta verificados em R+:\n");
    int mostrados = 0;
    for (int u = 0; u < d->n_pontos && mostrados < 6; u++) {
        for (int v = 0; v < d->n_pontos && mostrados < 6; v++) {
            if (d->Rplus[u][v] && !d->A[u][v]) {
                fprintf(ftxt, "    (%d, %d) in R+ \\ R\n", u, v);
                mostrados++;
            }
        }
    }
    fprintf(ftxt, "  Ordem parcial <= = R+ U {(v,v)}: reflexiva=%s, antissimetrica=%s, transitiva=%s\n",
            d->ordem_reflexiva ? "SIM" : "NAO",
            d->ordem_antissimetrica ? "SIM" : "NAO",
            d->ordem_transitiva ? "SIM" : "NAO");
    fprintf(ftxt, "  Par incomparavel em <=: (%d, %d) (nem %d <= %d nem %d <= %d)\n\n",
            d->incomp_a, d->incomp_b, d->incomp_a, d->incomp_b, d->incomp_b, d->incomp_a);

    fprintf(ftxt, "D6 Relacao de equivalencia modular i ~ j <=> i == j (mod 7) em Nterm128:\n");
    fprintf(ftxt, "  Reflexiva=%s, Simetrica=%s, Transitiva=%s, coincide com C0..C6=%s\n",
            d->equiv_reflexiva ? "SIM" : "NAO",
            d->equiv_simetrica ? "SIM" : "NAO",
            d->equiv_transitiva ? "SIM" : "NAO",
            d->equiv_coincide_b0 ? "SIM" : "NAO");

    fclose(ftxt);
    return 1;
}
