#ifndef MODULOS_H
#define MODULOS_H

#include "vtk.h"

/* --- Modulo B --- */
typedef struct {
    int n_segmentos;
    int tamanho[7];
    double comp_medio[7];
    double raio_medio[7];
    int soma_tamanhos;
    int particao_valida;
    int limite_pombos;
    int max_classe;
    int pombos_verificado;
} ResumoB0;

typedef struct {
    char modelo[128];
    int n_segmentos;
    int mdc_4_5;
    int resto_equiv; /* solucao unica modulo 20 */
    int qtd_direta;
    int qtd_equiv;
    int coincidem;
    double comp_medio;
    double raio_medio;
} ResumoB1CRT;

/* --- Modulo C --- */
typedef struct {
    int n_segmentos;
    double r_med;
    double l_med;
    int card_A;
    int card_B;
    int card_inter;
    int card_uniao;
    int identidade_valida;
} ResumoIE;

/* --- Modulo D (Nterm016: 32 pontos) --- */
#define N_PONTOS_016 32

typedef struct {
    int n_pontos;
    int n_pares_R;
    int A[N_PONTOS_016][N_PONTOS_016];
    int Rplus[N_PONTOS_016][N_PONTOS_016];
    int P[N_PONTOS_016][N_PONTOS_016]; /* fecho reflexivo-transitivo (ordem parcial) */
    int n_pares_Rplus;
    int n_pares_indiretos;
    int iteracoes_fecho;
    int tam_dom;
    int tam_im;
    int reflexiva;
    int simetrica;
    int antissimetrica;
    int transitiva;
    int p_eh_funcao;
    int ordem_reflexiva;
    int ordem_antissimetrica;
    int ordem_transitiva;
    int incomp_a;
    int incomp_b;
    int equiv_reflexiva;
    int equiv_simetrica;
    int equiv_transitiva;
    int equiv_coincide_b0;
} ResumoModuloD;

/* Modulo A */
int modulo_a_gerar_tabela_modelos(const ModeloVTK modelos[NUM_MODELOS_OFICIAIS],
                                  const char *caminho_csv);
int modulo_a_exportar_segmentos_csv(const ModeloVTK *m, const char *caminho_csv);

/* Modulo B */
int mdc_euclides(int a, int b);
int euclides_estendido(int a, int b, int *x, int *y);
void modulo_b0_executar(const ModeloVTK *m128, ResumoB0 *out);
void modulo_b1_crt_executar(const ModeloVTK *m, ResumoB1CRT *out);
int modulo_b_exportar(const ResumoB0 *b0, const ResumoB1CRT *crt128,
                      const ResumoB1CRT *crt512, const char *caminho_csv,
                      const char *caminho_txt);

/* Modulo C */
long long combinacao_2(int n);
long long pares_ordenados(int b, int t);
void modulo_c1_inclusao_exclusao(const ModeloVTK *m128, ResumoIE *out);
int modulo_c_executar_e_exportar(const ModeloVTK modelos[NUM_MODELOS_OFICIAIS],
                                 const char *caminho_csv, const char *caminho_txt);

/* Modulo D */
void modulo_d_analisar(const ModeloVTK *m016, const ModeloVTK *m128, ResumoModuloD *out);
int modulo_d_exportar(const ModeloVTK *m016, const ResumoModuloD *d,
                      const char *caminho_pares_csv,
                      const char *caminho_matriz_csv,
                      const char *caminho_txt);

#endif
