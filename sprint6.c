#include <stdio.h>
#include <string.h>
#include <math.h>

#define maxLeituras 100
#define tamLinha 256
#define tamNome 32

/* Dados de calibração de um sensor */
struct Sensor {
    char nome[tamNome];
    float ganho;
    float desvio;
};

/* Uma leitura registada (guarda o índice do sensor na tabela) */
struct Leitura {
    int sensor;
    int instante;
    int valor;
    float temp;
};

/* Estatísticas de um sensor */
struct Estatisticas {
    int n;
    float min;
    float max;
    float media;
    float desvio;
};

/* Devolve o índice do sensor na tabela, ou -1 se não existir */
int procurarSensor(const struct Sensor sensores[], int nSensores, const char nome[]) {
    for (int i = 0; i < nSensores; i++) {
        if (strcmp(sensores[i].nome, nome) == 0) {
            return i;
        }
    }
    return -1;
}

float converter(int x, struct Sensor s) {
    return s.ganho * x / 1023.0 + s.desvio;
}

int temperaturaValida(float temp) {
    return temp >= -10 && temp <= 190;
}

/* Lê linhas "SENSOR INSTANTE VALOR" até FIM, fim de ficheiro ou limite.
   Devolve o número de leituras guardadas. */
int lerLeituras(struct Leitura leituras[], int max,
                const struct Sensor sensores[], int nSensores) {
    char linha[tamLinha];
    char nome[tamNome];
    char resto;
    int instante, valor;
    int n = 0;

    while (n < max && fgets(linha, tamLinha, stdin) != NULL) {
        /* o %c final serve para detetar lixo depois do valor */
        int campos = sscanf(linha, "%31s %d %d %c", nome, &instante, &valor, &resto);

        if (campos == 1 && strcmp(nome, "FIM") == 0) {
            break;
        }

        if (campos < 1) {
            printf("Linha inválida\n");
            continue;
        }

        int s = procurarSensor(sensores, nSensores, nome);
        if (s == -1) {
            printf("Sensor desconhecido\n");
            continue;
        }

        if (campos != 3) {
            printf("Linha inválida\n");
            continue;
        }

        float temp = converter(valor, sensores[s]);
        if (!temperaturaValida(temp)) {
            printf("Valor fora da gama\n");
            continue;
        }

        printf("%.2f\n", temp);
        leituras[n].sensor = s;
        leituras[n].instante = instante;
        leituras[n].valor = valor;
        leituras[n].temp = temp;
        n++;
    }

    return n;
}

/* Calcula as estatísticas das leituras do sensor de índice s */
struct Estatisticas calcularEstatisticas(const struct Leitura leituras[], int n, int s) {
    struct Estatisticas e;
    float soma = 0;
    e.n = 0;

    for (int i = 0; i < n; i++) {
        if (leituras[i].sensor != s) continue;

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

    e.media = soma / e.n;

    float somaQuadrados = 0;
    for (int i = 0; i < n; i++) {
        if (leituras[i].sensor != s) continue;
        float dif = leituras[i].temp - e.media;
        somaQuadrados += dif * dif;
    }
    e.desvio = sqrt(somaQuadrados / e.n);

    return e;
}

void apresentarLeituras(const struct Leitura leituras[], int n, const struct Sensor sensores[]) {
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
        if (e.n == 0) continue;   /* sensor sem leituras */

        printf("\nSensor %s\n", sensores[s].nome);
        printf("Número de valores lidos: %d\n", e.n);
        printf("Temperatura mínima:    %6.2f\n", e.min);
        printf("Temperatura máxima:    %6.2f\n", e.max);
        printf("Temperatura média:     %6.2f\n", e.media);
        printf("Desvio-padrão:         %6.2f\n", e.desvio);
    }
}

int main() {
    /* Único ponto com a calibração: para acrescentar um sensor, basta uma linha nova */
    struct Sensor sensores[] = {
        {"TEMP1", 260, -20},
        {"TEMP2", 250, -15},
        {"TEMP3", 240, -10}
    };
    int nSensores = sizeof(sensores) / sizeof(sensores[0]);

    struct Leitura leituras[maxLeituras];

    int n = lerLeituras(leituras, maxLeituras, sensores, nSensores);

    if (n == 0) {
        printf("Não foram lidos valores.\n");
        return 0;
    }

    apresentarLeituras(leituras, n, sensores);
    apresentarEstatisticas(leituras, n, sensores, nSensores);

    return 0;
}
