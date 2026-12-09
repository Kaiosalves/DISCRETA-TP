#include "modulos.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

long long combinacao_2(int n) {
    if (n < 2) return 0;
    return (long long)n * (n - 1) / 2;
}

long long pares_ordenados(int b, int t) {
    return (long long)b * t;
}

static int cmp_double(const void *a, const void *b) {
    double da = *(const double *)a;
    double db = *(const double *)b;
    if (da < db) return -1;
    if (da > db) return 1;
    return 0;
}

static double calcular_mediana(const double *vals, int n) {
    double *copia = malloc((size_t)n * sizeof(double));
    for (int i = 0; i < n; i++) {
        copia[i] = vals[i];
    }
    qsort(copia, (size_t)n, sizeof(double), cmp_double);

    double med = (n % 2 == 1)
                     ? copia[n / 2]
                     : 0.5 * (copia[n / 2 - 1] + copia[n / 2]);
    free(copia);
    return med;
}

void modulo_c1_inclusao_exclusao(const ModeloVTK *m128, ResumoIE *out) {
    memset(out, 0, sizeof(*out));
    int n = m128->n_segmentos;
    out->n_segmentos = n;

    double *raios = calloc((size_t)n, sizeof(double));
    double *comps = calloc((size_t)n, sizeof(double));
    if (!raios || !comps) {
        free(raios);
        free(comps);
        return;
    }
    for (int i = 0; i < n; i++) {
        raios[i] = m128->segmentos[i].raio;
        comps[i] = m128->segmentos[i].comprimento;
    }

    out->r_med = calcular_mediana(raios, n);
    out->l_med = calcular_mediana(comps, n);

    for (int i = 0; i < n; i++) {
        int em_A = (raios[i] >= out->r_med);
        int em_B = (comps[i] >= out->l_med);
        if (em_A) out->card_A++;
        if (em_B) out->card_B++;
        if (em_A && em_B) out->card_inter++;
        if (em_A || em_B) out->card_uniao++;
    }

    out->identidade_valida = (out->card_uniao == out->card_A + out->card_B - out->card_inter);

    free(raios);
    free(comps);
}

int modulo_c_executar_e_exportar(const ModeloVTK modelos[NUM_MODELOS_OFICIAIS],
                                 const char *caminho_csv, const char *caminho_txt) {
    FILE *fcsv = fopen(caminho_csv, "w");
    if (!fcsv) return 0;

    fprintf(fcsv, "k,Nterm,V_real,E_real,B_real,T_real,e_k_recorrencia,"
                  "e_k_fechada,B_k_recorrencia,B_k_fechada,T_menos_1,dobro_T\n");

    int ek_rec = 31;
    int Bk_rec = 15;
    int pot2 = 1; /* 2^k */
    int todas_batem = 1;

    for (int k = 0; k < NUM_MODELOS_OFICIAIS; k++) {
        if (k > 0) {
            ek_rec = 2 * ek_rec + 1;
            Bk_rec = 2 * Bk_rec + 1;
            pot2 *= 2;
        }
        int ek_fechada = 32 * pot2 - 1;
        int Bk_fechada = 16 * pot2 - 1;
        const ModeloVTK *m = &modelos[k];

        if (ek_rec != m->n_segmentos || ek_fechada != m->n_segmentos ||
            Bk_rec != m->n_bifurcacoes || Bk_fechada != m->n_bifurcacoes ||
            m->n_bifurcacoes != m->n_terminais - 1 ||
            m->n_pontos != 2 * m->n_terminais) {
            todas_batem = 0;
        }

        fprintf(fcsv, "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
                k, m->n_term_esperado, m->n_pontos, m->n_segmentos,
                m->n_bifurcacoes, m->n_terminais,
                ek_rec, ek_fechada, Bk_rec, Bk_fechada,
                m->n_terminais - 1, 2 * m->n_terminais);
    }
    fclose(fcsv);

    /* Nterm016 (indice 0) e Nterm128 (indice 3) */
    const ModeloVTK *m016 = &modelos[0];
    const ModeloVTK *m128 = &modelos[3];
    ResumoIE ie;
    modulo_c1_inclusao_exclusao(m128, &ie);

    FILE *ftxt = fopen(caminho_txt, "w");
    if (!ftxt) return 0;

    fprintf(ftxt, "=== MODULO C1: TECNICAS DE CONTAGEM ===\n");
    fprintf(ftxt, "C1.1 Relacoes estruturais observadas nos 6 modelos:\n");
    fprintf(ftxt, "  B = T - 1 | |V| = 2T | |E| = 2T - 1 = B + T\n\n");

    fprintf(ftxt, "C1.2 Combinacao C(T, 2) - selecao de 2 terminais distintos (sem ordem/repeticao):\n");
    fprintf(ftxt, "  Nterm016 (T=%d): C(%d, 2) = %lld\n",
            m016->n_terminais, m016->n_terminais, combinacao_2(m016->n_terminais));
    fprintf(ftxt, "  Nterm128 (T=%d): C(%d, 2) = %lld\n\n",
            m128->n_terminais, m128->n_terminais, combinacao_2(m128->n_terminais));

    fprintf(ftxt, "C1.3 Pares ordenados (b, t) - Principio Multiplicativo (B * T):\n");
    fprintf(ftxt, "  Nterm016 (B=%d, T=%d): %lld\n",
            m016->n_bifurcacoes, m016->n_terminais,
            pares_ordenados(m016->n_bifurcacoes, m016->n_terminais));
    fprintf(ftxt, "  Nterm128 (B=%d, T=%d): %lld\n\n",
            m128->n_bifurcacoes, m128->n_terminais,
            pares_ordenados(m128->n_bifurcacoes, m128->n_terminais));

    fprintf(ftxt, "C1.4 Inclusao-exclusao geometrica 3D (Nterm128, |E|=%d):\n", ie.n_segmentos);
    fprintf(ftxt, "  r_med = %.7f | l_med = %.7f\n", ie.r_med, ie.l_med);
    fprintf(ftxt, "  |A| = %d | |B| = %d | |A inter B| = %d | |A uniao B| = %d\n",
            ie.card_A, ie.card_B, ie.card_inter, ie.card_uniao);
    fprintf(ftxt, "  Verificacao |A| + |B| - |A inter B| = %d (%s)\n\n",
            ie.card_A + ie.card_B - ie.card_inter,
            ie.identidade_valida ? "VERIFICADA" : "FALHA");

    fprintf(ftxt, "=== MODULO C2: RECORRENCIAS E VALIDACAO ===\n");
    fprintf(ftxt, "Recorrencia 1 (segmentos): e_0 = 31, e_k = 2*e_{k-1} + 1 => e_k = 32*2^k - 1\n");
    fprintf(ftxt, "Recorrencia 2 (bifurcacoes): B_0 = 15, B_k = 2*B_{k-1} + 1 => B_k = 16*2^k - 1\n");
    fprintf(ftxt, "Relacoes estruturais associadas: B = T - 1 e |V| = 2T\n");
    fprintf(ftxt, "Confronto com os 6 modelos reais VTK: %s\n",
            todas_batem ? "EXATO (0 divergencias)" : "DIVERGENTE");

    fclose(ftxt);
    return 1;
}
