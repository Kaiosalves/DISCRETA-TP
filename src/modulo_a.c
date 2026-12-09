#include "modulos.h"

#include <stdio.h>

int modulo_a_gerar_tabela_modelos(const ModeloVTK modelos[NUM_MODELOS_OFICIAIS],
                                  const char *caminho_csv) {
    FILE *fp = fopen(caminho_csv, "w");
    if (!fp) return 0;

    fprintf(fp, "arquivo,Nterm,pontos_V,segmentos_E,terminais_T,bifurcacoes_B,"
                "ponto_entrada,comprimento_medio,raio_medio,validacao\n");

    for (int i = 0; i < NUM_MODELOS_OFICIAIS; i++) {
        double comp_m = 0.0, raio_m = 0.0;
        vtk_medias_globais(&modelos[i], &comp_m, &raio_m, NULL, NULL, NULL, NULL);
        fprintf(fp, "%s,%d,%d,%d,%d,%d,%d,%.7f,%.7f,%s\n",
                modelos[i].nome,
                modelos[i].n_term_esperado,
                modelos[i].n_pontos,
                modelos[i].n_segmentos,
                modelos[i].n_terminais,
                modelos[i].n_bifurcacoes,
                modelos[i].ponto_entrada,
                comp_m,
                raio_m,
                modelos[i].msg_validacao);
    }

    fclose(fp);
    return 1;
}

int modulo_a_exportar_segmentos_csv(const ModeloVTK *m, const char *caminho_csv) {
    FILE *fp = fopen(caminho_csv, "w");
    if (!fp) return 0;

    fprintf(fp, "id,u,v,raio,comprimento_3d,mx,my,mz\n");
    for (int i = 0; i < m->n_segmentos; i++) {
        const Segmento *s = &m->segmentos[i];
        fprintf(fp, "%d,%d,%d,%.7f,%.7f,%.7f,%.7f,%.7f\n",
                s->id, s->u, s->v, s->raio, s->comprimento,
                s->medio.x, s->medio.y, s->medio.z);
    }

    fclose(fp);
    return 1;
}
