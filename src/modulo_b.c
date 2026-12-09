#include "modulos.h"

#include <stdio.h>
#include <string.h>

int mdc_euclides(int a, int b) {
    while (b != 0) {
        int r = a % b;
        a = b;
        b = r;
    }
    return a < 0 ? -a : a;
}

int euclides_estendido(int a, int b, int *x, int *y) {
    if (b == 0) {
        *x = 1;
        *y = 0;
        return a;
    }
    int x1 = 0, y1 = 0;
    int g = euclides_estendido(b, a % b, &x1, &y1);
    *x = y1;
    *y = x1 - (a / b) * y1;
    return g;
}

void modulo_b0_executar(const ModeloVTK *m128, ResumoB0 *out) {
    memset(out, 0, sizeof(*out));
    out->n_segmentos = m128->n_segmentos;

    double soma_comp[7] = {0.0};
    double soma_raio[7] = {0.0};

    for (int i = 0; i < m128->n_segmentos; i++) {
        int j = m128->segmentos[i].id % 7;
        out->tamanho[j]++;
        soma_comp[j] += m128->segmentos[i].comprimento;
        soma_raio[j] += m128->segmentos[i].raio;
    }

    for (int j = 0; j < 7; j++) {
        out->soma_tamanhos += out->tamanho[j];
        if (out->tamanho[j] > 0) {
            out->comp_medio[j] = soma_comp[j] / out->tamanho[j];
            out->raio_medio[j] = soma_raio[j] / out->tamanho[j];
        }
        if (out->tamanho[j] > out->max_classe) {
            out->max_classe = out->tamanho[j];
        }
    }

    /* Cada identificador pertence a uma unica classe i mod 7, logo C_j e C_k sao disjuntas. */
    out->particao_valida = (out->soma_tamanhos == m128->n_segmentos);
    out->limite_pombos = (m128->n_segmentos + 7 - 1) / 7; /* teto(|E|/7) */
    out->pombos_verificado = (out->max_classe >= out->limite_pombos);
}

void modulo_b1_crt_executar(const ModeloVTK *m, ResumoB1CRT *out) {
    memset(out, 0, sizeof(*out));
    snprintf(out->modelo, sizeof(out->modelo), "%s", m->nome);
    out->n_segmentos = m->n_segmentos;

    /* Sistema: i == 1 (mod 4), i == 2 (mod 5) */
    int m1 = 4, a1 = 1;
    int m2 = 5, a2 = 2;
    out->mdc_4_5 = mdc_euclides(m1, m2);

    /* Pelo TCR: i = a1 + m1 * k, com m1*k == (a2 - a1) (mod m2). */
    int x = 0, y = 0;
    euclides_estendido(m1, m2, &x, &y); /* 4*x + 5*y = 1 => x mod 5 e o inverso de 4 mod 5 */
    int inv_m1_mod_m2 = ((x % m2) + m2) % m2;
    int diff = (((a2 - a1) % m2) + m2) % m2;
    int k = (inv_m1_mod_m2 * diff) % m2;
    int M = m1 * m2; /* 20 */
    out->resto_equiv = (a1 + m1 * k) % M; /* 17 */

    double soma_comp = 0.0;
    double soma_raio = 0.0;
    int coincidem = 1;

    for (int i = 0; i < m->n_segmentos; i++) {
        int id = m->segmentos[i].id;
        int cond_direta = ((id % 4) == 1) && ((id % 5) == 2);
        int cond_equiv = ((id % M) == out->resto_equiv);

        if (cond_direta != cond_equiv) {
            coincidem = 0;
        }
        if (cond_direta) {
            out->qtd_direta++;
            soma_comp += m->segmentos[i].comprimento;
            soma_raio += m->segmentos[i].raio;
        }
        if (cond_equiv) {
            out->qtd_equiv++;
        }
    }

    out->coincidem = coincidem && (out->qtd_direta == out->qtd_equiv);
    if (out->qtd_direta > 0) {
        out->comp_medio = soma_comp / out->qtd_direta;
        out->raio_medio = soma_raio / out->qtd_direta;
    }
}

int modulo_b_exportar(const ResumoB0 *b0, const ResumoB1CRT *crt128,
                      const ResumoB1CRT *crt512, const char *caminho_csv,
                      const char *caminho_txt) {
    FILE *fcsv = fopen(caminho_csv, "w");
    if (!fcsv) return 0;

    fprintf(fcsv, "classe_j,cardinalidade_Cj,comprimento_medio,raio_medio\n");
    for (int j = 0; j < 7; j++) {
        fprintf(fcsv, "%d,%d,%.7f,%.7f\n",
                j, b0->tamanho[j], b0->comp_medio[j], b0->raio_medio[j]);
    }
    fclose(fcsv);

    FILE *ftxt = fopen(caminho_txt, "w");
    if (!ftxt) return 0;

    fprintf(ftxt, "=== MODULO B0: CLASSES MODULARES (m = 7, Nterm128) ===\n");
    fprintf(ftxt, "Total de segmentos |E|: %d\n", b0->n_segmentos);
    fprintf(ftxt, "Soma das classes: %d | Particao valida: %s\n",
            b0->soma_tamanhos, b0->particao_valida ? "SIM" : "NAO");
    fprintf(ftxt, "Principio da casa dos pombos: teto(%d/7) = %d | max |Cj| = %d (%s)\n\n",
            b0->n_segmentos, b0->limite_pombos, b0->max_classe,
            b0->pombos_verificado ? "VERIFICADO" : "FALHA");

    fprintf(ftxt, "=== MODULO B1 (TRILHA 1): EUCLIDES + TEOREMA CHINES DO RESTO ===\n");
    fprintf(ftxt, "Sistema: i == 1 (mod 4), i == 2 (mod 5)\n");
    fprintf(ftxt, "mdc(4, 5) = %d (coprimos)\n", crt128->mdc_4_5);
    fprintf(ftxt, "Congruencia equivalente: i == %d (mod 20)\n\n", crt128->resto_equiv);

    const ResumoB1CRT *lista[2] = {crt128, crt512};
    for (int idx = 0; idx < 2; idx++) {
        const ResumoB1CRT *c = lista[idx];
        fprintf(ftxt, "Modelo %s (|E|=%d):\n", c->modelo, c->n_segmentos);
        fprintf(ftxt, "  Selecionados (direto): %d | (equivalente): %d | Coincidem: %s\n",
                c->qtd_direta, c->qtd_equiv, c->coincidem ? "SIM" : "NAO");
        fprintf(ftxt, "  Comprimento medio: %.7f | Raio medio: %.7f\n\n",
                c->comp_medio, c->raio_medio);
    }

    fprintf(ftxt, "Nota (criterio de pertinencia): o identificador i depende da ordem de\n"
                  "armazenamento no arquivo VTK e serve para consulta deterministica/reprodutivel,\n"
                  "nao atribuindo propriedade fisiologica especial as classes.\n");

    fclose(ftxt);
    return 1;
}
