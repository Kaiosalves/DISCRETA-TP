#include "vtk.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *ARQUIVOS_VTK_OFICIAIS[NUM_MODELOS_OFICIAIS] = {
    "tree3D_Nterm016.vtk",
    "tree3D_Nterm032.vtk",
    "tree3D_Nterm064.vtk",
    "tree3D_Nterm128.vtk",
    "tree3D_Nterm256.vtk",
    "tree3D_Nterm512.vtk"
};

const int NTERM_OFICIAIS[NUM_MODELOS_OFICIAIS] = {16, 32, 64, 128, 256, 512};

static int inferir_nterm(const char *nome) {
    for (int i = 0; i < NUM_MODELOS_OFICIAIS; i++) {
        if (strcmp(nome, ARQUIVOS_VTK_OFICIAIS[i]) == 0) {
            return NTERM_OFICIAIS[i];
        }
    }
    return -1;
}

static int pular_ate_palavra(FILE *fp, const char *alvo) {
    char tok[128];
    while (fscanf(fp, "%127s", tok) == 1) {
        if (strcmp(tok, alvo) == 0) {
            return 1;
        }
    }
    return 0;
}

int vtk_carregar(const char *dir_entrada, const char *nome_arquivo, ModeloVTK *m) {
    memset(m, 0, sizeof(*m));
    snprintf(m->nome, sizeof(m->nome), "%s", nome_arquivo);
    m->n_term_esperado = inferir_nterm(nome_arquivo);
    m->ponto_entrada = -1;

    char caminho[512];
    if (dir_entrada != NULL && dir_entrada[0] != '\0') {
        size_t len = strlen(dir_entrada);
        if (dir_entrada[len - 1] == '/') {
            snprintf(caminho, sizeof(caminho), "%s%s", dir_entrada, nome_arquivo);
        } else {
            snprintf(caminho, sizeof(caminho), "%s/%s", dir_entrada, nome_arquivo);
        }
    } else {
        snprintf(caminho, sizeof(caminho), "%s", nome_arquivo);
    }

    FILE *fp = fopen(caminho, "r");
    if (!fp) {
        snprintf(m->msg_validacao, sizeof(m->msg_validacao),
                 "Erro ao abrir arquivo %.200s", nome_arquivo);
        return 0;
    }

    if (!pular_ate_palavra(fp, "POINTS")) {
        snprintf(m->msg_validacao, sizeof(m->msg_validacao), "Secao POINTS ausente");
        fclose(fp);
        return 0;
    }

    char tipo[64];
    int n_pts = 0;
    if (fscanf(fp, "%d %63s", &n_pts, tipo) != 2 || n_pts <= 0) {
        snprintf(m->msg_validacao, sizeof(m->msg_validacao), "Cabecalho POINTS invalido");
        fclose(fp);
        return 0;
    }

    m->n_pontos = n_pts;
    m->pontos = calloc((size_t)n_pts, sizeof(Ponto));
    m->grau_entrada = calloc((size_t)n_pts, sizeof(int));
    m->grau_saida = calloc((size_t)n_pts, sizeof(int));
    if (!m->pontos || !m->grau_entrada || !m->grau_saida) {
        snprintf(m->msg_validacao, sizeof(m->msg_validacao), "Falha de memoria para pontos");
        fclose(fp);
        vtk_liberar(m);
        return 0;
    }

    for (int i = 0; i < n_pts; i++) {
        if (fscanf(fp, "%lf %lf %lf", &m->pontos[i].x, &m->pontos[i].y, &m->pontos[i].z) != 3) {
            snprintf(m->msg_validacao, sizeof(m->msg_validacao), "Erro ao ler ponto %d", i);
            fclose(fp);
            vtk_liberar(m);
            return 0;
        }
    }

    if (!pular_ate_palavra(fp, "LINES")) {
        snprintf(m->msg_validacao, sizeof(m->msg_validacao), "Secao LINES ausente");
        fclose(fp);
        vtk_liberar(m);
        return 0;
    }

    int n_seg = 0, n_vals = 0;
    if (fscanf(fp, "%d %d", &n_seg, &n_vals) != 2 || n_seg <= 0 || n_vals != 3 * n_seg) {
        snprintf(m->msg_validacao, sizeof(m->msg_validacao), "Cabecalho LINES invalido");
        fclose(fp);
        vtk_liberar(m);
        return 0;
    }

    m->n_segmentos = n_seg;
    m->segmentos = calloc((size_t)n_seg, sizeof(Segmento));
    if (!m->segmentos) {
        snprintf(m->msg_validacao, sizeof(m->msg_validacao), "Falha de memoria para segmentos");
        fclose(fp);
        vtk_liberar(m);
        return 0;
    }

    int indices_validos = 1;
    int segmentos_lidos = 0;
    for (int i = 0; i < n_seg; i++) {
        int qtd = 0, u = -1, v = -1;
        if (fscanf(fp, "%d %d %d", &qtd, &u, &v) != 3 || qtd != 2) {
            snprintf(m->msg_validacao, sizeof(m->msg_validacao), "Linha %d invalida em LINES", i);
            fclose(fp);
            vtk_liberar(m);
            return 0;
        }
        segmentos_lidos++;
        m->segmentos[i].id = i;
        m->segmentos[i].u = u;
        m->segmentos[i].v = v;

        if (u < 0 || u >= n_pts || v < 0 || v >= n_pts) {
            indices_validos = 0;
        } else {
            double dx = m->pontos[v].x - m->pontos[u].x;
            double dy = m->pontos[v].y - m->pontos[u].y;
            double dz = m->pontos[v].z - m->pontos[u].z;
            m->segmentos[i].comprimento = sqrt(dx * dx + dy * dy + dz * dz);
            m->segmentos[i].medio.x = 0.5 * (m->pontos[u].x + m->pontos[v].x);
            m->segmentos[i].medio.y = 0.5 * (m->pontos[u].y + m->pontos[v].y);
            m->segmentos[i].medio.z = 0.5 * (m->pontos[u].z + m->pontos[v].z);
            m->grau_saida[u]++;
            m->grau_entrada[v]++;
        }
    }

    if (!pular_ate_palavra(fp, "CELL_DATA")) {
        snprintf(m->msg_validacao, sizeof(m->msg_validacao), "Secao CELL_DATA ausente");
        fclose(fp);
        vtk_liberar(m);
        return 0;
    }

    int n_cells = 0;
    if (fscanf(fp, "%d", &n_cells) != 1 || n_cells != n_seg) {
        snprintf(m->msg_validacao, sizeof(m->msg_validacao), "CELL_DATA diverge de LINES");
        fclose(fp);
        vtk_liberar(m);
        return 0;
    }

    char s1[64], s2[64], s3[64];
    if (fscanf(fp, "%63s %63s %63s", s1, s2, s3) != 3 || strcmp(s1, "scalars") != 0) {
        snprintf(m->msg_validacao, sizeof(m->msg_validacao), "Declaracao scalars ausente");
        fclose(fp);
        vtk_liberar(m);
        return 0;
    }

    if (!pular_ate_palavra(fp, "LOOKUP_TABLE")) {
        snprintf(m->msg_validacao, sizeof(m->msg_validacao), "LOOKUP_TABLE ausente");
        fclose(fp);
        vtk_liberar(m);
        return 0;
    }
    if (fscanf(fp, "%63s", s1) != 1) {
        snprintf(m->msg_validacao, sizeof(m->msg_validacao), "Nome de LOOKUP_TABLE ausente");
        fclose(fp);
        vtk_liberar(m);
        return 0;
    }

    int raios_lidos = 0;
    for (int i = 0; i < n_seg; i++) {
        if (fscanf(fp, "%lf", &m->segmentos[i].raio) != 1) {
            break;
        }
        raios_lidos++;
    }
    fclose(fp);

    /* Identificacao estrutural dos pontos (A4): entrada, terminais e bifurcacoes */
    for (int p = 0; p < n_pts; p++) {
        int in = m->grau_entrada[p];
        int out = m->grau_saida[p];
        if (in > m->max_grau_entrada) {
            m->max_grau_entrada = in;
        }
        if (in == 0 && out == 1) {
            m->n_entradas++;
            m->ponto_entrada = p;
        } else if (in == 1 && out == 0) {
            m->n_terminais++;
        } else if (in == 1 && out == 2) {
            m->n_bifurcacoes++;
        } else {
            m->n_outros++;
        }
    }

    int ok_seg = (segmentos_lidos == n_seg);
    int ok_raios = (raios_lidos == n_seg);
    int ok_topo = (m->n_entradas == 1 && m->ponto_entrada == 0 &&
                   m->n_outros == 0 && m->max_grau_entrada == 1);

    if (indices_validos && ok_seg && ok_raios && ok_topo) {
        m->valido = 1;
        snprintf(m->msg_validacao, sizeof(m->msg_validacao), "OK");
    } else {
        m->valido = 0;
        snprintf(m->msg_validacao, sizeof(m->msg_validacao),
                 "inconsistencia(idx=%d,seg=%d,raios=%d,topo=%d)",
                 indices_validos, ok_seg, ok_raios, ok_topo);
    }
    return 1;
}

void vtk_liberar(ModeloVTK *m) {
    free(m->pontos);
    free(m->segmentos);
    free(m->grau_entrada);
    free(m->grau_saida);
    m->pontos = NULL;
    m->segmentos = NULL;
    m->grau_entrada = NULL;
    m->grau_saida = NULL;
}

void vtk_medias_globais(const ModeloVTK *m, double *comp_medio, double *raio_medio,
                        double *comp_min, double *comp_max,
                        double *raio_min, double *raio_max) {
    double soma_l = 0.0, soma_r = 0.0;
    double lmin = m->segmentos[0].comprimento, lmax = lmin;
    double rmin = m->segmentos[0].raio, rmax = rmin;

    for (int i = 0; i < m->n_segmentos; i++) {
        double l = m->segmentos[i].comprimento;
        double r = m->segmentos[i].raio;
        soma_l += l;
        soma_r += r;
        if (l < lmin) lmin = l;
        if (l > lmax) lmax = l;
        if (r < rmin) rmin = r;
        if (r > rmax) rmax = r;
    }

    if (comp_medio) *comp_medio = soma_l / m->n_segmentos;
    if (raio_medio) *raio_medio = soma_r / m->n_segmentos;
    if (comp_min) *comp_min = lmin;
    if (comp_max) *comp_max = lmax;
    if (raio_min) *raio_min = rmin;
    if (raio_max) *raio_max = rmax;
}
