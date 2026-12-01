#pragma once
#include "Inimigo.h"
#include "raylib.h"
#include <stdbool.h>

#define GRADE_COLUNAS        32
#define GRADE_LINHAS         24
#define GRADE_TAM_CELULA     160.0f
#define GRADE_CAP_CELULA     32
#define GRADE_MAX_RESULTADOS 512

typedef struct CelulaGrade {
    int indices[GRADE_CAP_CELULA];
    int qtd;
} CelulaGrade;

typedef struct GradeEspacial {
    CelulaGrade celulas[GRADE_LINHAS][GRADE_COLUNAS];
    Vector2 origem;   // canto superior esquerdo em coords de mundo
} GradeEspacial;

/**
 * @brief Reconstrói a grade centralizada em 'centro'. Custo O(n).
 * Deve ser chamada a cada frame ANTES das consultas de colisão.
 */
void reconstruirGrade( GradeEspacial *g,
                       const Inimigo inimigos[], int qtdInimigos,
                       Vector2 centro );

/**
 * @brief Devolve em 'saida' os índices dos inimigos cujas células podem
 * conter colisão com um círculo de centro 'pos' e raio 'raio'.
 * Retorna a quantidade encontrada.
 */
int consultarGrade( const GradeEspacial *g,
                    Vector2 pos, float raio,
                    int *saida, int maxSaida );