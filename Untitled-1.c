/*
Luis Mera Mujico : l.mera1@udc.es
Ruben Vermudez Vara : r.bermudez@udc.es
Marcos García de Azpiazu : marcos.graciadea@udc.es
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <sys/time.h>

#define MIN(X,Y) ((X) < (Y) ? (X) : (Y))
#define LONGITUD_CLAVE 30
#define LONGITUD_SINONIMOS 300
#define TAM_ABIERTA 19069

/* --- ESTRUCTURAS --- */

typedef struct {
    char clave [LONGITUD_CLAVE];
    char sinonimos [LONGITUD_SINONIMOS];
} item;

typedef struct entrada {
    int ocupada;
    char clave [LONGITUD_CLAVE];
    char sinonimos [LONGITUD_SINONIMOS];
} entrada;

typedef int pos;
typedef entrada *tabla_cerrada;

typedef struct nodo {
    char clave[LONGITUD_CLAVE];
    char sinonimos[LONGITUD_SINONIMOS];
    struct nodo *siguiente;
} nodo;

typedef nodo *pnodo;
typedef nodo *lista;
typedef lista *tabla_abierta;

/* --- FUNCIONES AUXILIARES --- */

double microsegundos() {
   struct timeval t;
   if (gettimeofday(&t, NULL) < 0 )
      return 0.0;
   return (t.tv_usec + t.tv_sec * 1000000.0);
}

void inicializar_semilla() {
    srand(time(NULL));
}

unsigned int dispersionA(char *clave, int tamTabla) {
    int i, n = MIN(8, strlen(clave));
    unsigned int valor = clave[0];
    for (i = 1; i < n; i++)
        valor += clave[i];
    return valor % tamTabla;
}

unsigned int dispersionB(char *clave, int tamTabla) {
    int i, n = MIN(8, strlen(clave));
    unsigned int valor = clave[0];
    for (i = 1; i < n; i++)
        valor = (valor<<5) + clave[i]; 
    return valor % tamTabla;
}

/* Hardcodeada para el test de clase */
unsigned int ndispersion(char *clave, int tamTabla) {
    if (strcmp(clave, "ANA")==0) return 7;
    if (strcmp(clave, "JOSE")==0) return 7;
    if (strcmp(clave, "OLGA")==0) return 7;
    return 6;
}

int leer_sinonimos(item *datos) {
    char c;
    int i, j;
    FILE *archivo;

    if ((archivo = fopen("sinonimos.txt", "r")) == NULL) {
        printf("Error al abrir 'sinonimos.txt'\n");
        return(EXIT_FAILURE);
    }
    
    // CORRECCIÓN: Usar %29s para evitar buffer overflow si una palabra es muy larga
    for (i = 0; fscanf(archivo, "%29s", datos[i].clave) != EOF; i++) {
        if ((c = fgetc(archivo)) != '\t') {
            printf("Error al leer el tabulador\n");
            return(EXIT_FAILURE);
        }
        for (j = 0; (c = fgetc(archivo)) != '\n'; j++) {
            if (j < LONGITUD_SINONIMOS - 1)
                datos[i].sinonimos[j] = c;
        }
        datos[i].sinonimos[j] = '\0';
    }
    
    if (fclose(archivo) != 0) {
        printf("Error al cerrar el fichero\n");
        return(EXIT_FAILURE);
    }
    return(i);
}

/* --- TABLA CERRADA --- */

void inicializar_cerrada(tabla_cerrada *diccionario, int tam) {
    // Si ya tenía memoria, la liberamos antes para evitar leaks
    if (*diccionario != NULL) {
        free(*diccionario);
    }
    *diccionario = malloc(tam * sizeof(entrada));
    if (*diccionario == NULL) {
        printf("Error al asignar memoria para la tabla cerrada\n");
        exit(EXIT_FAILURE);
    }
    for (int i = 0; i < tam; i++) {
        (*diccionario)[i].ocupada = 0;  
    }
}

pos buscar_cerrada(char *clave, tabla_cerrada diccionario, int tam, 
                   int *colisiones,
                   unsigned int (*dispersion)(char *, int),
                   unsigned int (*resol_colisiones)
                                (int pos_ini, int num_intento)) {
    pos pos_ini = dispersion(clave, tam);
    *colisiones = 0;
    pos pos_actual;
    int i;

    for (i = 0; i < tam; i++) {
        pos_actual = resol_colisiones(pos_ini, i) % tam;
        
        if (diccionario[pos_actual].ocupada == 0) {
            return pos_actual; // Hueco libre encontrado
        }
        if (diccionario[pos_actual].ocupada == 1 && 
            strcmp(diccionario[pos_actual].clave, clave) == 0) {
            return pos_actual; // Clave encontrada
        }
        (*colisiones)++;
    }
    return -1; // Tabla llena o no encontrado tras recorrer todo
}

int insertar_cerrada(char *clave, char *sinonimos, tabla_cerrada *diccionario, 
                     int tam,
                     unsigned int (*dispersion)(char *, int),
                     unsigned int (*resol_colisiones)
                                  (int pos_ini, int num_intento)) {
    int colisiones = 0;
    pos posicion = buscar_cerrada(clave, *diccionario, tam, &colisiones, dispersion, resol_colisiones);
    
    if (posicion != -1) {
        if ((*diccionario)[posicion].ocupada == 0) {  
            (*diccionario)[posicion].ocupada = 1;
            strncpy((*diccionario)[posicion].clave, clave, LONGITUD_CLAVE);
            strncpy((*diccionario)[posicion].sinonimos, sinonimos, LONGITUD_SINONIMOS);
            return colisiones;
        } else {
            // Ya existe la clave, actualizamos sinonimos o no hacemos nada.
            // Para la práctica cuenta como inserción exitosa sin añadir colisiones extra
            return colisiones; 
        }
    }
    printf("La tabla está llena o error, no se puede insertar\n");
    return -1;  
}

void mostrar_cerrada(tabla_cerrada diccionario, int tam) {
    int i;
    for (i = 0; i < tam; i++) {
        if (diccionario[i].ocupada == 1) {
            printf("Posición %d: Clave = %s\n", i, diccionario[i].clave);
        } else {
            printf("Posición %d: Vacía\n", i);
        }
    }
}

unsigned int resolucion_lineal(int pos_ini, int num_intento) {
    return (pos_ini + num_intento);  
}

unsigned int resolucion_cuadratica(int pos_ini, int num_intento) {
    return (pos_ini + num_intento * num_intento);  
}

unsigned int resolucion_doble(int pos_ini, int num_intento) {
    unsigned int incremento_secundario = 10007 - (pos_ini % 10007);
    return (pos_ini + num_intento * incremento_secundario);
}

/* --- TABLA ABIERTA --- */

void inicializar_abierta(tabla_abierta *diccionario, int tam) {
    *diccionario = (tabla_abierta)malloc(tam * sizeof(lista));
    if (*diccionario == NULL) {
        printf("Error de memoria\n");
        exit(EXIT_FAILURE);
    }
    for (int i = 0; i < tam; i++) {
        (*diccionario)[i] = NULL;
    }
}

void liberar_abierta(tabla_abierta *diccionario, int tam) {
    for (int i = 0; i < tam; i++) {
        pnodo actual = (*diccionario)[i];
        while (actual != NULL) {
            pnodo temp = actual;
            actual = actual->siguiente;
            free(temp);
        }
    }
    free(*diccionario);
}

pnodo buscar_abierta(char *clave, tabla_abierta diccionario, int tam, 
                     int *colisiones, unsigned int (*dispersion)(char *, int)) {
    unsigned int pos = dispersion(clave, tam);
    *colisiones = 0;
    pnodo actual = diccionario[pos];

    while (actual != NULL) {
        if (strcmp(actual->clave, clave) == 0) {
            return actual;
        }
        (*colisiones)++; 
        actual = actual->siguiente;
    }
    return NULL;
}

int insertar_abierta(char *clave, char *sinonimos, tabla_abierta diccionario, 
                     int tam, unsigned int (*dispersion)(char *, int)) {
    unsigned int pos = dispersion(clave, tam);
    int colisiones = 0;
    
    /* Contamos colisiones (longitud actual de la lista) */
    pnodo actual = diccionario[pos];
    while (actual != NULL) {
        colisiones++;
        actual = actual->siguiente;
    }

    /* Insertar al inicio */
    pnodo nuevo = (pnodo)malloc(sizeof(nodo));
    if (nuevo == NULL) {
        printf("Error de memoria\n");
        exit(EXIT_FAILURE);
    }
    strcpy(nuevo->clave, clave);
    strcpy(nuevo->sinonimos, sinonimos);
    
    nuevo->siguiente = diccionario[pos];
    diccionario[pos] = nuevo;

    return colisiones;
}

void mostrar_abierta(tabla_abierta diccionario, int tam) {
    for (int i = 0; i < tam; i++) {
        printf("%d-", i);
        if (diccionario[i] != NULL) {
            printf("[");
            pnodo actual = diccionario[i];
            while (actual != NULL) {
                printf("(%s)", actual->clave);
                if (actual->siguiente != NULL) printf(" ");
                actual = actual->siguiente;
            }
            printf("]");
        } else {
            printf("[]");
        }
        printf("\n");
    }
}

/* --- TESTS Y MEDICIONES --- */

void testAbierta(const char *nombre_dispersion) {
    int tam = 11, i, colisiones = 0, colisiones_busqueda;
    tabla_abierta ta;
    item elem;
    char claves[][7] = {"ANA", "LUIS", "JOSE", "OLGA", "ROSA", "IVAN", "CARLOS"};
    
    inicializar_abierta(&ta, tam);

    for (i = 0; i < 6; i++) {
        strcpy(elem.clave, claves[i]);
        strcpy(elem.sinonimos, ""); 
        colisiones += insertar_abierta(elem.clave, elem.sinonimos, ta, tam, ndispersion);
    }

    printf("***TABLA ABIERTA %s\n", nombre_dispersion);
    mostrar_abierta(ta, tam);
    printf("numero total de colisiones: %d\n", colisiones);

    for (i = 0; i < 7; i++) {
        pnodo p = buscar_abierta(claves[i], ta, tam, &colisiones_busqueda, ndispersion);
        if (p != NULL) {
            printf("Al buscar: %s, encuentro: %s, colisiones: %d\n", 
                   claves[i], p->clave, colisiones_busqueda);
        } else {
            printf("No encuentro: %s\n", claves[i]);
        }
    }
    
    liberar_abierta(&ta, tam);
    printf("\n");
}

void testCerrada(const char *nombre_dispersion, 
                 unsigned int (*resol_colisiones)
                              (int pos_ini, int num_intento)) {
                              
    int tam = 11, i, posicion, colisiones = 0;
    tabla_cerrada tc = NULL; // Importante inicializar a NULL
    item elem;
    char claves[][7] = {"ANA","LUIS", "JOSE","OLGA","ROSA","IVAN","CARLOS"};
    
    inicializar_cerrada(&tc, tam);  

    for (i = 0; i < 6; i++) {
        strcpy(elem.clave, claves[i]);
        strcpy(elem.sinonimos, "");  
        colisiones += insertar_cerrada(elem.clave, elem.sinonimos, &tc, tam, 
                                       ndispersion, resol_colisiones);
    }

    printf(" ***TABLA CERRADA %s\n", nombre_dispersion);
    printf(" {\n");
    mostrar_cerrada(tc, tam);
    printf("}\n");
    printf("Número total de colisiones durante la inserción: %d\n\n", colisiones);

    for (i = 0; i < 7; i++) {  
        int colisiones_busqueda = 0;
        posicion = buscar_cerrada(claves[i], tc, tam, &colisiones_busqueda, 
                                  ndispersion, resol_colisiones);
        if (posicion != -1) {
            printf("Buscar %s: encontrado en posición %d con %d colisiones\n", 
                    claves[i], posicion, colisiones_busqueda);
        } else {
            printf("No se encontró la clave: %s con %d colisiones\n", 
            claves[i], colisiones_busqueda);
        }
    }

    free(tc); 
    printf("\n");
}

/* MODIFICADO: Acepta doble puntero (**diccionario) para actualizar la referencia del caller */
void testCerradaConDispersion(tabla_cerrada *diccionario, int tam,
                              unsigned int (*dispersion)(char *, int), 
                              const char *nombre_dispersion, 
                              item *datos, int num_items, 
                              unsigned int (*resol_colisiones)
                              (int pos_ini, int num_intento),
                              const char *nombre_resolucion) {
    
    // Esto re-inicializa (malloc) la tabla y actualiza el puntero original
    inicializar_cerrada(diccionario, tam);

    int colisiones_totales = 0;
    for (int i = 0; i < num_items; i++) {
        colisiones_totales += insertar_cerrada(datos[i].clave, 
                                               datos[i].sinonimos, diccionario, 
                                               tam, dispersion, 
                                               resol_colisiones);
    }

    printf("**Dispersión %s con dispersion %s\n", nombre_resolucion, nombre_dispersion);
    printf("Insertando %d elementos...Número total de colisiones: %d\n", num_items, colisiones_totales);
}

double medirTiempos(tabla_cerrada diccionario, 
                    int tam, item *datos,
                    unsigned int (*dispersion)(char *, int),
                    unsigned int (*resol_colisiones)(int, int),
                    int n) {
    double inicio, fin, t, t1, t2;
    int i, j, k = 1000, colisiones_dummy, ran;
 
    inicio = microsegundos();
    for (j = 0; j < n; j++){
        ran = rand() % 19062;
        buscar_cerrada(datos[ran].clave, diccionario, tam, 
                       &colisiones_dummy, dispersion, resol_colisiones);
    }
    fin = microsegundos();
    t = fin - inicio;
       
    if (t < 500) {
        printf("(*)");
        inicio = microsegundos();
        for (i = 0; i < k; i++) {           
            for (j = 0; j < n; j++){
                ran = rand() % 19062;
                buscar_cerrada(datos[ran].clave, diccionario, tam, 
                               &colisiones_dummy, dispersion, resol_colisiones);
            }
        }
        fin = microsegundos();
        t1 = fin - inicio;
        inicio = microsegundos();
        for (i = 0; i < k; i++) {           
            for (j = 0; j < n; j++){
                ran = rand() % 19062;
            }
        }
        fin = microsegundos();
        t2 = fin - inicio;
        t = (t1 - t2) / k;
    }
    return t;
}

double medirTiemposAbierta(tabla_abierta diccionario, int tam, item *datos,
                           unsigned int (*dispersion)(char *, int),
                           int n) {
    double inicio, fin, t, t1, t2;
    int i, j, k = 1000, colisiones_dummy, ran;

    inicio = microsegundos();
    for (j = 0; j < n; j++) {
        ran = rand() % 19062;
        buscar_abierta(datos[ran].clave, diccionario, tam, &colisiones_dummy, dispersion);
    }
    fin = microsegundos();
    t = fin - inicio;

    if (t < 500) {
        printf("(*)");
        inicio = microsegundos();
        for (i = 0; i < k; i++) {
            for (j = 0; j < n; j++) {
                ran = rand() % 19062;
                buscar_abierta(datos[ran].clave, diccionario, tam, &colisiones_dummy, dispersion);
            }
        }
        fin = microsegundos();
        t1 = fin - inicio;
        
        inicio = microsegundos();
        for (i = 0; i < k; i++) {
            for (j = 0; j < n; j++) {
                ran = rand() % 19062;
            }
        }
        fin = microsegundos();
        t2 = fin - inicio;
        t = (t1 - t2) / k;
    }
    return t;
}

/* --- FUNCIONES DE ANÁLISIS --- */

void analisisL(tabla_cerrada *diccionario, int tam, item *datos, int num_items) {
    double tiempo;
    int n;

    // Pasamos &diccionario (o diccionario si ya es puntero doble)
    // Como recibimos tabla_cerrada* (que es entrada**), pasamos diccionario directamente
    testCerradaConDispersion(diccionario, tam, dispersionA, "dispersionA", 
                             datos, num_items, resolucion_lineal, "lineal");
                             
    printf("Buscando claves en la tabla cerrada...\n");
    printf("\t      n\t\t\t  t(n)\t\t     t(n)/n^0.8\t\t t(n)/n\t\t\t     t(n)/n*log(n)\n");
    for (n = 125; n <= 16000; n *= 2) {        
        tiempo = medirTiempos(*diccionario, tam, datos, dispersionA, 
                              resolucion_lineal, n);
        printf("\t% 8d\t% 14.5f\t\t% 14.12f\t\t% 14.12f\t\t% 14.12f\n",
               n, tiempo, tiempo / pow(n, 0.8), tiempo / pow(n, 1), tiempo / (n*log2(n)));
    }
    printf("\n");

    // Reutiliza la tabla reinicializándola
    testCerradaConDispersion(diccionario, tam, dispersionB, "dispersionB", 
                             datos, num_items, resolucion_lineal, "lineal");
                             
    printf("Buscando claves en la tabla cerrada...\n");
    printf("\t      n\t\t\t  t(n)\t\t     t(n)/n^0.8\t\t t(n)/n\t\t\t     t(n)/n*log(n)\n");
    for (n = 125; n <= 16000; n *= 2) {        
        tiempo = medirTiempos(*diccionario, tam, datos, dispersionB, 
                              resolucion_lineal, n);
        printf("\t% 8d\t% 14.5f\t\t% 14.12f\t\t% 14.12f\t\t% 14.12f\n",
               n, tiempo, tiempo / pow(n, 0.8), tiempo / pow(n, 1), tiempo / (n*log2(n)));
    }
    printf("\n");
}

void analisisC(tabla_cerrada *diccionario, int tam, item *datos, int num_items) {
    double tiempo;
    int n;

    testCerradaConDispersion(diccionario, tam, dispersionA, "dispersionA", 
                             datos, num_items, resolucion_cuadratica, "cuadrática");
                             
    printf("Buscando claves en la tabla cerrada...\n");
    printf("\t      n\t\t\t  t(n)\t\t     t(n)/n^0.8\t\t t(n)/n^0.9\t\t     t(n)/n*log(n)\n");
    for (n = 125; n <= 16000; n *= 2) {        
        tiempo = medirTiempos(*diccionario, tam, datos, dispersionA, 
                              resolucion_cuadratica, n);
        printf("\t% 8d\t% 14.5f\t\t% 14.12f\t\t% 14.12f\t\t% 14.12f\n",
               n, tiempo, tiempo / pow(n, 0.8), tiempo / pow(n,1.00001), tiempo / (n*log2(n)));
    }
    printf("\n");

    testCerradaConDispersion(diccionario, tam, dispersionB, "dispersionB", 
                             datos, num_items, resolucion_cuadratica, "cuadrática");
                             
    printf("Buscando claves en la tabla cerrada...\n");
    printf("\t      n\t\t\t  t(n)\t\t     t(n)/n^0.8\t\t t(n)/n\t\t\t     t(n)/n*log(n)\n");
    for (n = 125; n <= 16000; n *= 2) {        
        tiempo = medirTiempos(*diccionario, tam, datos, dispersionB, 
                              resolucion_cuadratica, n);
        printf("\t% 8d\t% 14.5f\t\t% 14.12f\t\t% 14.12f\t\t% 14.12f\n",
               n, tiempo, tiempo / pow(n, 0.8), tiempo / n, tiempo / (n*log2(n)));
    }
    printf("\n");
}

void analisisD(tabla_cerrada *diccionario, int tam, item *datos, int num_items) {
    double tiempo;
    int n;

    testCerradaConDispersion(diccionario, tam, dispersionA, "dispersionA", 
                             datos, num_items, resolucion_doble, "doble");
                             
    printf("Buscando claves en la tabla cerrada...\n");
    printf("\t      n\t\t\t  t(n)\t\t     t(n)/n^0.8\t\t t(n)/n^0.95\t\t     t(n)/n*log(n)\n");
    for (n = 125; n <= 16000; n *= 2) {        
        tiempo = medirTiempos(*diccionario, tam, datos, dispersionA, 
                              resolucion_doble, n);
        printf("\t% 8d\t% 14.5f\t\t% 14.12f\t\t% 14.12f\t\t% 14.12f\n",
               n, tiempo, tiempo / pow(n, 0.8), tiempo / pow(n, 0.95), tiempo / (n*log2(n)));
    }
    printf("\n");

    testCerradaConDispersion(diccionario, tam, dispersionB, "dispersionB", 
                             datos, num_items, resolucion_doble, "doble");
                             
    printf("Buscando claves en la tabla cerrada...\n");
    printf("\t      n\t\t\t  t(n)\t\t     t(n)/n^0.8\t\t t(n)/n^0.95\t\t     t(n)/n*log(n)\n");
    for (n = 125; n <= 16000; n *= 2) {        
        tiempo = medirTiempos(*diccionario, tam, datos, dispersionB,
                              resolucion_doble, n);
        printf("\t% 8d\t% 14.5f\t\t% 14.12f\t\t% 14.12f\t\t% 14.12f\n",
               n, tiempo, tiempo / pow(n, 0.8), tiempo / pow(n, 0.95), tiempo / (n*log2(n)));
    }
    printf("\n");
}

void analisisAbierta(tabla_abierta diccionario, int tam, item *datos, int num_items) {
    double tiempo;
    int n, colisiones_totales = 0;

    /* --- Dispersión A --- */
    inicializar_abierta(&diccionario, tam);
    for (int i = 0; i < num_items; i++) {
        colisiones_totales += insertar_abierta(datos[i].clave, datos[i].sinonimos, diccionario, tam, dispersionA);
    }
    printf("**Tablas de dispersion abierta con dispersion A\n");
    printf("Insertando %d elementos... Numero total de colisiones: %d\n", num_items, colisiones_totales);
    
    printf("Buscando n elementos...\n");
    printf("\t      n\t\t\t  t(n)\t\t     t(n)/n\n");
    for (n = 125; n <= 16000; n *= 2) {
        tiempo = medirTiemposAbierta(diccionario, tam, datos, dispersionA, n);
        printf("\t% 8d\t% 14.5f\t\t% 14.12f\n", n, tiempo, tiempo/n);
    }
    liberar_abierta(&diccionario, tam);
    printf("\n");

    /* --- Dispersión B --- */
    colisiones_totales = 0;
    inicializar_abierta(&diccionario, tam);
    for (int i = 0; i < num_items; i++) {
        colisiones_totales += insertar_abierta(datos[i].clave, datos[i].sinonimos, diccionario, tam, dispersionB);
    }
    printf("**Tablas de dispersion abierta con dispersion B\n");
    printf("Insertando %d elementos... Numero total de colisiones: %d\n", num_items, colisiones_totales);

    printf("Buscando n elementos...\n");
    printf("\t      n\t\t\t  t(n)\t\t     t(n)/n\n");
    for (n = 125; n <= 16000; n *= 2) {
        tiempo = medirTiemposAbierta(diccionario, tam, datos, dispersionB, n);
        printf("\t% 8d\t% 14.5f\t\t% 14.12f\n", n, tiempo, tiempo/n);
    }
    liberar_abierta(&diccionario, tam);
    printf("\n");
}

int main(){
    inicializar_semilla();
    
    // CORRECCIÓN: Asignación dinámica para evitar Stack Overflow
    item *datos = malloc(19062 * sizeof(item));
    if (datos == NULL) {
        printf("Error de memoria para datos\n");
        return EXIT_FAILURE;
    }

    int num_items = leer_sinonimos(datos);
    int tam_cerrada = 38197;

    // Tests de validación (Fig 1)
    testAbierta("ABIERTA");
    testCerrada("LINEAL", resolucion_lineal);
    testCerrada("CUADRATICA", resolucion_cuadratica);
    testCerrada("DOBLE", resolucion_doble);
    
    // Análisis Empírico
    // 1. Abierta
    tabla_abierta ta;
    analisisAbierta(ta, TAM_ABIERTA, datos, num_items);
    
    // 2. Cerrada
    // Usamos NULL para indicar que inicializar_cerrada debe hacer el primer malloc
    tabla_cerrada d = NULL; 
    
    // Pasamos &d para que las funciones modifiquen el puntero real
    analisisL(&d, tam_cerrada, datos, num_items);
    analisisC(&d, tam_cerrada, datos, num_items);
    analisisD(&d, tam_cerrada, datos, num_items);
    
    if (d != NULL) free(d);
    free(datos); // Liberar memoria grande
    return 0;
}