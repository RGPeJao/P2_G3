#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define tamLinha 256
#define tamNome 32

struct Sensor {
    char nome[tamNome];
    float ganho;
    float desvio;
    float tempMin;
    float tempMax;
};

struct Leitura {
    int sensor;
    int instante;
    int valor;
    float temp;
};

struct Estatisticas {
    int n;
    float min;
    float max;
    float media;
    float desvio;
};

int lerSensores(struct Sensor **sensores) {
    char linha[tamLinha];
    char resto;
    int n = 0;
    int cap = 0;
    struct Sensor *lista = NULL;

    FILE *f = fopen("sensores.csv", "r");
    if (f == NULL) {
        fprintf(stderr, "Erro ao abrir sensores.csv\n");
        return 0;
    }

    if (fgets(linha, tamLinha, f) == NULL) {
        fprintf(stderr, "Ficheiro sensores.csv sem dados\n");
        fclose(f);
        return 0;
    }

    linha[strcspn(linha, "\r\n")] = '\0';
    if (strcmp(linha, "Nome,ganho,desvio,tMin,tMax") != 0) {
        fprintf(stderr, "Cabeçalho inválido em sensores.csv\n");
        fclose(f);
        return 0;
    }

    while (fgets(linha, tamLinha, f) != NULL) {
        struct Sensor s;
        int campos = sscanf(linha, "%31[^,],%f,%f,%f,%f %c",
                            s.nome,
                            &s.ganho,
                            &s.desvio,
                            &s.tempMin,
                            &s.tempMax,
                            &resto);
        if (campos != 5) {
            fprintf(stderr, "Linha inválida em sensores.csv\n");
            continue;
        }

        if (n == cap) {
            int novaCap = (cap == 0) ? 4 : cap * 2;
            struct Sensor *novo = realloc(lista, (size_t)novaCap * sizeof(struct Sensor));
            if (novo == NULL) {
                fprintf(stderr, "Sem memória para guardar mais sensores\n");
                free(lista);
                fclose(f);
                return 0;
            }
            lista = novo;
            cap = novaCap;
        }

        lista[n] = s;
        n++;
    }

    fclose(f);

    if (n == 0) {
        fprintf(stderr, "Ficheiro sensores.csv sem dados\n");
        free(lista);
        return 0;
    }

    *sensores = lista;
    return n;
}

int procurarSensor(const struct Sensor sensores[], int nSensores, const char nome[]) {
    for (int i = 0; i < nSensores; i++) {
        if (strcmp(sensores[i].nome, nome) == 0) {
            return i;
        }
    }
    return -1;
}

float conversor(int x, struct Sensor s) {
    return (float)(s.ganho * x / 1023.0 + s.desvio);
}

int temperaturaValida(float temp, struct Sensor s) {
    return temp >= s.tempMin && temp <= s.tempMax;
}

int lerLeituras(FILE *f, const char nomeFich[],
                struct Leitura **leituras, int *n, int *cap,
                const struct Sensor sensores[], int nSensores) {
    char linha[tamLinha];
    char nome[tamNome];
    char resto;
    int instante, valor;

    if (fgets(linha, tamLinha, f) == NULL) {
        linha[0] = '\0';
    }
    linha[strcspn(linha, "\r\n")] = '\0';
    if (strcmp(linha, "sensor,instante,valor") != 0) {
        fprintf(stderr, "Cabeçalho inválido em %s\n", nomeFich);
        return -1;
    }

    while (fgets(linha, tamLinha, f) != NULL) {
        linha[strcspn(linha, "\r\n")] = '\0';
        int campos = sscanf(linha, "%31[^,],%d,%d %c", nome, &instante, &valor, &resto);

        if (campos == 1 && strcmp(nome, "FIM") == 0) {
            break;
        }

        if (campos != 3) {
            printf("Linha inválida\n");
            continue;
        }

        int s = procurarSensor(sensores, nSensores, nome);
        if (s == -1) {
            printf("Sensor desconhecido\n");
            continue;
        }

        float temp = conversor(valor, sensores[s]);
        if (!temperaturaValida(temp, sensores[s])) {
            printf("Valor fora da gama\n");
            continue;
        }

        if (*n == *cap) {
            int novaCap = (*cap == 0) ? 16 : (*cap) * 2;
            struct Leitura *novo = realloc(*leituras, (size_t)novaCap * sizeof(struct Leitura));
            if (novo == NULL) {
                fprintf(stderr, "Sem memória para guardar mais leituras\n");
                return -2;
            }
            *leituras = novo;
            *cap = novaCap;
        }

        printf("[%s]: %.2f (t=%d)\n", sensores[s].nome, temp, instante);
        (*leituras)[*n].sensor = s;
        (*leituras)[*n].instante = instante;
        (*leituras)[*n].valor = valor;
        (*leituras)[*n].temp = temp;
        (*n)++;
    }

    return 0;
}

struct Estatisticas calcularEstatisticas(const struct Leitura leituras[], int n, int s) {
    struct Estatisticas e = {0};
    double soma = 0.0;

    for (int i = 0; i < n; i++) {
        if (leituras[i].sensor != s) {
            continue;
        }
        if (e.n == 0) {
            e.min = leituras[i].temp;
            e.max = leituras[i].temp;
        }
        if (leituras[i].temp < e.min) e.min = leituras[i].temp;
        if (leituras[i].temp > e.max) e.max = leituras[i].temp;

        soma += leituras[i].temp;
        e.n++;
    }

    if (e.n == 0) {
        return e;
    }

    double media = soma / e.n;
    e.media = (float)media;

    double somaQuadrados = 0.0;
    for (int i = 0; i < n; i++) {
        if (leituras[i].sensor != s) {
            continue;
        }
        double dif = leituras[i].temp - media;
        somaQuadrados += dif * dif;
    }
    e.desvio = (float)sqrt(somaQuadrados / e.n);

    return e;
}

void apresentarLeituras(const struct Leitura leituras[], int n,
                        const struct Sensor sensores[]) {
    printf("\nLeituras registadas (sensor instante: valor -> temperatura):\n");
    for (int i = 0; i < n; i++) {
        printf("%s %d: %3d -> %6.2f\n",
               sensores[leituras[i].sensor].nome,
               leituras[i].instante,
               leituras[i].valor,
               leituras[i].temp);
    }
}

void apresentarEstatisticas(const struct Leitura leituras[], int n,
                            const struct Sensor sensores[], int nSensores) {
    for (int s = 0; s < nSensores; s++) {
        struct Estatisticas e = calcularEstatisticas(leituras, n, s);
        if (e.n == 0) {
            continue;
        }

        printf("\nSensor %s\n", sensores[s].nome);
        printf("Número de valores lidos: %d\n", e.n);
        printf("Temperatura mínima: %7.2f\n", e.min);
        printf("Temperatura máxima: %7.2f\n", e.max);
        printf("Temperatura média:  %7.2f\n", e.media);
        printf("Desvio-padrão:      %7.2f\n", e.desvio);
    }
}

FILE *pedirFicheiro(char nomeFich[tamLinha]) {
    FILE *f = NULL;

    while (f == NULL) {
        printf("Nome do ficheiro de dados: ");
        if (fgets(nomeFich, tamLinha, stdin) == NULL) {
            return NULL;
        }
        nomeFich[strcspn(nomeFich, "\r\n")] = '\0';
        f = fopen(nomeFich, "r");
        if (f == NULL) {
            printf("Ficheiro não encontrado\n");
        }
    }

    return f;
}

int main(int argc, char *argv[]) {
    struct Sensor *sensores = NULL;
    int nSensores = lerSensores(&sensores);

    if (nSensores == 0) {
        return 1;
    }

    struct Leitura *leituras = NULL;
    int n = 0;
    int cap = 0;
    int ficheirosAbertos = 0;

    if (argc > 1) {
        for (int i = 1; i < argc; i++) {
            FILE *f = fopen(argv[i], "r");
            if (f == NULL) {
                fprintf(stderr, "Erro ao abrir %s\n", argv[i]);
                continue;
            }
            ficheirosAbertos++;
            int estado = lerLeituras(f, argv[i], &leituras, &n, &cap, sensores, nSensores);
            fclose(f);
            if (estado == -2) {
                break;
            }
        }
    }

    if (argc == 1 || ficheirosAbertos == 0) {
        char nomeFich[tamLinha];
        FILE *f = pedirFicheiro(nomeFich);
        if (f == NULL) {
            free(leituras);
            free(sensores);
            return 1;
        }
        int estado = lerLeituras(f, nomeFich, &leituras, &n, &cap, sensores, nSensores);
        fclose(f);
        if (estado == -1) {
            free(leituras);
            free(sensores);
            return 1;
        }
    }

    if (n == 0) {
        printf("Não foram lidos valores.\n");
        free(leituras);
        free(sensores);
        return 0;
    }

    apresentarLeituras(leituras, n, sensores);
    apresentarEstatisticas(leituras, n, sensores, nSensores);

    free(leituras);
    free(sensores);

    return 0;
}
