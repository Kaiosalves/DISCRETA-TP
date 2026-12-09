#include "../src/modulos.h"
#include "../src/vtk.h"

#include <stdio.h>

static int verificar(const char *id_teste, int condicao, const char *detalhe) {
    printf("[%s] %s -- %s\n", id_teste, condicao ? "PASSOU" : "FALHOU", detalhe);
    return condicao ? 0 : 1;
}

int main(int argc, char **argv) {
    const char *dir_entrada = (argc > 1) ? argv[1] : "dados_modelos3D";
    ModeloVTK modelos[NUM_MODELOS_OFICIAIS];
    int falhas = 0;

    /* T1: Processa todos os seis VTK sem alteracoes manuais */
    int t1_ok = 1;
    for (int i = 0; i < NUM_MODELOS_OFICIAIS; i++) {
        if (!vtk_carregar(dir_entrada, ARQUIVOS_VTK_OFICIAIS[i], &modelos[i]) ||
            !modelos[i].valido) {
            t1_ok = 0;
        }
    }
    falhas += verificar("T1", t1_ok, "Leitura e validacao dos 6 arquivos VTK originais");

    /* T2: Quantidades |V|, |E|, T, B coincidem com Tabela 1 */
    const int ref_V[6] = {32, 64, 128, 256, 512, 1024};
    const int ref_E[6] = {31, 63, 127, 255, 511, 1023};
    const int ref_T[6] = {16, 32, 64, 128, 256, 512};
    const int ref_B[6] = {15, 31, 63, 127, 255, 511};
    int t2_ok = 1;
    for (int i = 0; i < NUM_MODELOS_OFICIAIS; i++) {
        if (modelos[i].n_pontos != ref_V[i] ||
            modelos[i].n_segmentos != ref_E[i] ||
            modelos[i].n_terminais != ref_T[i] ||
            modelos[i].n_bifurcacoes != ref_B[i] ||
            modelos[i].ponto_entrada != 0) {
            t2_ok = 0;
        }
    }
    falhas += verificar("T2", t2_ok, "Totais |V|, |E|, T, B e entrada=0 coincidem com a Tabela 1");

    /* Modulo D para Nterm016 e Nterm128 */
    ResumoModuloD d;
    modulo_d_analisar(&modelos[0], &modelos[3], &d);

    /* T3: Matriz pai-filho de Nterm016 32x32 com 31 entradas iguais a 1 */
    int soma_A = 0;
    for (int u = 0; u < 32; u++) {
        for (int v = 0; v < 32; v++) {
            soma_A += d.A[u][v];
        }
    }
    int t3_ok = (d.n_pontos == 32 && soma_A == 31 && d.n_pares_R == 31 && d.p_eh_funcao);
    falhas += verificar("T3", t3_ok, "Matriz pai-filho de Nterm016 32x32 com 31 entradas iguais a 1");

    /* T4: R+ de Nterm016 produz exemplos corretos de ancestralidade indireta e ordem parcial */
    int t4_ok = (d.n_pares_Rplus > d.n_pares_R) &&
                d.Rplus[0][12] && !d.A[0][12] &&
                d.Rplus[0][25] && !d.A[0][25] &&
                d.ordem_reflexiva && d.ordem_antissimetrica && d.ordem_transitiva &&
                (d.incomp_a >= 0 && d.incomp_b >= 0);
    falhas += verificar("T4", t4_ok, "Fecho transitivo R+ e ordem parcial <= de Nterm016 validados");

    /* T5: Identidade de inclusao-exclusao fecha numericamente em Nterm128 */
    ResumoIE ie;
    modulo_c1_inclusao_exclusao(&modelos[3], &ie);
    int t5_ok = ie.identidade_valida &&
                (ie.card_uniao == ie.card_A + ie.card_B - ie.card_inter);
    falhas += verificar("T5", t5_ok, "Inclusao-exclusao fecha em Nterm128 (|A U B| = |A| + |B| - |A n B|)");

    /* T6: Recorrencia deduzida reproduz os seis valores observados */
    int ek = 31, Bk = 15, pot2 = 1;
    int t6_ok = 1;
    for (int k = 0; k < NUM_MODELOS_OFICIAIS; k++) {
        if (k > 0) {
            ek = 2 * ek + 1;
            Bk = 2 * Bk + 1;
            pot2 *= 2;
        }
        if (ek != modelos[k].n_segmentos || (32 * pot2 - 1) != modelos[k].n_segmentos ||
            Bk != modelos[k].n_bifurcacoes || (16 * pot2 - 1) != modelos[k].n_bifurcacoes) {
            t6_ok = 0;
        }
    }
    falhas += verificar("T6", t6_ok, "Recorrencia e_k = 32*2^k - 1 e B_k = 16*2^k - 1 reproduzem os 6 VTK");

    /* T7: Soma das 7 frequencias de B0 = |E| de Nterm128 e Trilha 1 (TCR) conferivel */
    ResumoB0 b0;
    ResumoB1CRT crt128, crt512;
    modulo_b0_executar(&modelos[3], &b0);
    modulo_b1_crt_executar(&modelos[3], &crt128);
    modulo_b1_crt_executar(&modelos[5], &crt512);
    int t7_ok = b0.particao_valida && b0.pombos_verificado &&
                crt128.mdc_4_5 == 1 && crt128.resto_equiv == 17 &&
                crt128.coincidem && crt512.coincidem &&
                crt128.qtd_direta > 0 && crt512.qtd_direta > 0;
    falhas += verificar("T7", t7_ok, "Particao mod 7 (soma=255, pombos>=37) e Trilha 1 TCR (mod 20==17) conferidas");

    for (int i = 0; i < NUM_MODELOS_OFICIAIS; i++) {
        vtk_liberar(&modelos[i]);
    }

    printf("\nResumo dos testes: %d/7 aprovados.\n", 7 - falhas);
    return falhas == 0 ? 0 : 1;
}
