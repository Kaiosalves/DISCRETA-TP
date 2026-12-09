#ifndef VTK_H
#define VTK_H

#define NUM_MODELOS_OFICIAIS 6

typedef struct {
    double x;
    double y;
    double z;
} Ponto;

typedef struct {
    int id;
    int u;
    int v;
    double raio;
    double comprimento;
    Ponto medio;
} Segmento;

typedef struct {
    char nome[128];
    int n_term_esperado;
    int n_pontos;
    int n_segmentos;
    Ponto *pontos;
    Segmento *segmentos;
    int *grau_entrada;
    int *grau_saida;
    int ponto_entrada;
    int n_entradas;
    int n_terminais;
    int n_bifurcacoes;
    int n_outros;
    int max_grau_entrada;
    int valido;
    char msg_validacao[256];
} ModeloVTK;

extern const char *ARQUIVOS_VTK_OFICIAIS[NUM_MODELOS_OFICIAIS];
extern const int NTERM_OFICIAIS[NUM_MODELOS_OFICIAIS];

/* Carrega um arquivo VTK ASCII POLYDATA, calcula comprimentos/pontos médios e valida a estrutura. */
int vtk_carregar(const char *dir_entrada, const char *nome_arquivo, ModeloVTK *m);

/* Libera a memória alocada para o modelo. */
void vtk_liberar(ModeloVTK *m);

/* Calcula comprimento médio e raio médio de todos os segmentos do modelo. */
void vtk_medias_globais(const ModeloVTK *m, double *comp_medio, double *raio_medio,
                        double *comp_min, double *comp_max,
                        double *raio_min, double *raio_max);

#endif
