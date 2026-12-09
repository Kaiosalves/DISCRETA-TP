#include "modulos.h"
#include "vtk.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

static int garantir_diretorio(const char *dir) {
    if (mkdir(dir, 0755) == 0) return 1;
    if (errno == EEXIST) return 1;
    return 0;
}

static void imprimir_resumo_modelo(FILE *out, const ModeloVTK *m,
                                   const ResumoB0 *b0, const ResumoB1CRT *crt) {
    double l_med = 0.0, r_med = 0.0, l_min = 0.0, l_max = 0.0, r_min = 0.0, r_max = 0.0;
    vtk_medias_globais(m, &l_med, &r_med, &l_min, &l_max, &r_min, &r_max);

    fprintf(out, "CCO EXPLORER -- RESUMO MATEMATICO\n");
    fprintf(out, "Arquivo:                  %s\n", m->nome);
    fprintf(out, "Pontos (V):               %d\n", m->n_pontos);
    fprintf(out, "Segmentos (E):            %d\n", m->n_segmentos);
    fprintf(out, "Terminais (T):            %d\n", m->n_terminais);
    fprintf(out, "Bifurcacoes (B):          %d\n", m->n_bifurcacoes);
    fprintf(out, "Ponto de entrada:         %d\n", m->ponto_entrada);
    if (m->n_pontos == 32) {
        fprintf(out, "Matriz da relacao:        %d x %d (%d entradas iguais a 1)\n",
                m->n_pontos, m->n_pontos, m->n_segmentos);
    } else {
        fprintf(out, "Lista da relacao:         %d pares ordenados (matriz %d x %d opcional)\n",
                m->n_segmentos, m->n_pontos, m->n_pontos);
    }
    fprintf(out, "Comprimentos 3D:          min=%.7f, medio=%.7f, max=%.7f\n",
            l_min, l_med, l_max);
    fprintf(out, "Raios por segmento:       min=%.7f, medio=%.7f, max=%.7f\n",
            r_min, r_med, r_max);
    fprintf(out, "Relacao pai-filho:        %d pares ordenados (ex.: (%d,%d), (%d,%d))\n",
            m->n_segmentos,
            m->segmentos[0].u, m->segmentos[0].v,
            m->segmentos[1].u, m->segmentos[1].v);
    fprintf(out, "Recorrencia entre modelos: e_k = 2*e_{k-1} + 1 (e_0=31) => e_k = 32*2^k - 1\n");
    fprintf(out, "Consulta modular (mod 7): |C0..C6| = [%d,%d,%d,%d,%d,%d,%d] (soma=%d)\n",
            b0->tamanho[0], b0->tamanho[1], b0->tamanho[2], b0->tamanho[3],
            b0->tamanho[4], b0->tamanho[5], b0->tamanho[6], b0->soma_tamanhos);
    fprintf(out, "Trilha 1 (TCR mod 20==%d): %d segmentos | l_med=%.7f | r_med=%.7f\n",
            crt->resto_equiv, crt->qtd_direta, crt->comp_medio, crt->raio_medio);
    fprintf(out, "Validacao:                %s\n", m->msg_validacao);
}

static void mostrar_ajuda(const char *prog) {
    printf("Uso: %s [--entrada DIR] [--saida DIR] [--modelo ARQUIVO.vtk | --todos]\n", prog);
    printf("  --entrada DIR   Diretorio com os arquivos VTK (padrao: dados_modelos3D)\n");
    printf("  --saida DIR     Diretorio de saida para CSV/TXT (padrao: resultados)\n");
    printf("  --modelo ARQ    Processa um modelo especifico e exibe o Resumo Matematico\n");
    printf("  --todos         Processa os 6 modelos e gera todos os resultados (padrao)\n");
    printf("  --ajuda         Exibe esta mensagem\n");
}

int main(int argc, char **argv) {
    const char *dir_entrada = "dados_modelos3D";
    const char *dir_saida = "resultados";
    const char *modelo_unico = NULL;
    int modo_todos = 1;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--entrada") == 0 && i + 1 < argc) {
            dir_entrada = argv[++i];
        } else if (strcmp(argv[i], "--saida") == 0 && i + 1 < argc) {
            dir_saida = argv[++i];
        } else if (strcmp(argv[i], "--modelo") == 0 && i + 1 < argc) {
            modelo_unico = argv[++i];
            modo_todos = 0;
        } else if (strcmp(argv[i], "--todos") == 0) {
            modo_todos = 1;
        } else if (strcmp(argv[i], "--ajuda") == 0 || strcmp(argv[i], "-h") == 0) {
            mostrar_ajuda(argv[0]);
            return 0;
        } else {
            fprintf(stderr, "Opcao desconhecida: %s\n", argv[i]);
            mostrar_ajuda(argv[0]);
            return 1;
        }
    }

    if (!modo_todos && modelo_unico != NULL) {
        ModeloVTK m;
        if (!vtk_carregar(dir_entrada, modelo_unico, &m)) {
            fprintf(stderr, "Falha ao carregar %s: %s\n", modelo_unico, m.msg_validacao);
            return 1;
        }
        ResumoB0 b0;
        ResumoB1CRT crt;
        modulo_b0_executar(&m, &b0);
        modulo_b1_crt_executar(&m, &crt);
        imprimir_resumo_modelo(stdout, &m, &b0, &crt);
        vtk_liberar(&m);
        return 0;
    }

    if (!garantir_diretorio(dir_saida)) {
        fprintf(stderr, "Nao foi possivel criar o diretorio de saida: %s\n", dir_saida);
        return 1;
    }

    ModeloVTK modelos[NUM_MODELOS_OFICIAIS];
    for (int i = 0; i < NUM_MODELOS_OFICIAIS; i++) {
        if (!vtk_carregar(dir_entrada, ARQUIVOS_VTK_OFICIAIS[i], &modelos[i])) {
            fprintf(stderr, "Falha ao carregar %s: %s\n",
                    ARQUIVOS_VTK_OFICIAIS[i], modelos[i].msg_validacao);
            for (int j = 0; j < i; j++) vtk_liberar(&modelos[j]);
            return 1;
        }
    }

    char p_tab[512], p_seg128[512], p_b_csv[512], p_b_txt[512];
    char p_c_csv[512], p_c_txt[512], p_d_pares[512], p_d_mat[512], p_d_txt[512];
    char p_res016[512], p_res128[512];

    snprintf(p_tab, sizeof(p_tab), "%s/tabela_seis_modelos.csv", dir_saida);
    snprintf(p_seg128, sizeof(p_seg128), "%s/segmentos_Nterm128.csv", dir_saida);
    snprintf(p_b_csv, sizeof(p_b_csv), "%s/modulo_b_classes_mod7.csv", dir_saida);
    snprintf(p_b_txt, sizeof(p_b_txt), "%s/modulo_b_trilha1_crt.txt", dir_saida);
    snprintf(p_c_csv, sizeof(p_c_csv), "%s/modulo_c_recorrencias.csv", dir_saida);
    snprintf(p_c_txt, sizeof(p_c_txt), "%s/modulo_c_combinatoria_recorrencias.txt", dir_saida);
    snprintf(p_d_pares, sizeof(p_d_pares), "%s/modulo_d_pares_R_Nterm016.csv", dir_saida);
    snprintf(p_d_mat, sizeof(p_d_mat), "%s/modulo_d_matriz_A_Nterm016.csv", dir_saida);
    snprintf(p_d_txt, sizeof(p_d_txt), "%s/modulo_d_analise_Nterm016.txt", dir_saida);
    snprintf(p_res016, sizeof(p_res016), "%s/resumo_Nterm016.txt", dir_saida);
    snprintf(p_res128, sizeof(p_res128), "%s/resumo_Nterm128.txt", dir_saida);

    /* Modulo A */
    modulo_a_gerar_tabela_modelos(modelos, p_tab);
    modulo_a_exportar_segmentos_csv(&modelos[3], p_seg128); /* Nterm128 */

    /* Modulo B */
    ResumoB0 b0_128, b0_016;
    ResumoB1CRT crt016, crt128, crt512;
    modulo_b0_executar(&modelos[0], &b0_016);
    modulo_b0_executar(&modelos[3], &b0_128);
    modulo_b1_crt_executar(&modelos[0], &crt016);
    modulo_b1_crt_executar(&modelos[3], &crt128);
    modulo_b1_crt_executar(&modelos[5], &crt512);
    modulo_b_exportar(&b0_128, &crt128, &crt512, p_b_csv, p_b_txt);

    /* Modulo C */
    modulo_c_executar_e_exportar(modelos, p_c_csv, p_c_txt);

    /* Modulo D */
    ResumoModuloD mod_d;
    modulo_d_analisar(&modelos[0], &modelos[3], &mod_d);
    modulo_d_exportar(&modelos[0], &mod_d, p_d_pares, p_d_mat, p_d_txt);

    /* Resumos individuais de conferencia */
    FILE *fr016 = fopen(p_res016, "w");
    if (fr016) {
        imprimir_resumo_modelo(fr016, &modelos[0], &b0_016, &crt016);
        fclose(fr016);
    }
    FILE *fr128 = fopen(p_res128, "w");
    if (fr128) {
        imprimir_resumo_modelo(fr128, &modelos[3], &b0_128, &crt128);
        fclose(fr128);
    }

    imprimir_resumo_modelo(stdout, &modelos[0], &b0_016, &crt016);
    printf("\nArquivos gerados com sucesso em '%s/'.\n", dir_saida);

    for (int i = 0; i < NUM_MODELOS_OFICIAIS; i++) {
        vtk_liberar(&modelos[i]);
    }
    return 0;
}
