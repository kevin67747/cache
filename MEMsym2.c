#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#define NUM_FILAS 8     //numero de las filas totales de la cache
#define TAM_LINEA 16       //tama;o de las lineas de la cache 
#define TAM_RAM 4096    //tama;o total de la ram

typedef struct {
    unsigned char ETQ;      //creacion de la etiqueta
    unsigned char Data[TAM_LINEA];  //contenido de los datos de la linea actual de la cache
} T_CACHE_LINE;
//variables globales
int globaltime = 0;
int numfallos = 0;


void LimpiarCACHE(T_CACHE_LINE tbl[NUM_FILAS]){    
    for (int x = 0; x < NUM_FILAS; x++){
        tbl[x].ETQ = 0xFF;
        for (int n = 0; n < TAM_LINEA; n++){
            tbl[x].Data[n] = 0x23;
        }
    }
}
 // funcion que limpia la cache actual, devolviendola al valor seleccionado en el enunciado(xFF)
 //TBL es la cache en su totalidad, siendo esta cada fila de la cache, entonces hay que limpiar dentro de cada fila la etiqueta
 //y tambien los datos dentro de estas
 //dejando la etiqueta inicializada en 0xff y los datos en 0x23


void VolcarCACHE(T_CACHE_LINE tbl[NUM_FILAS]){
    for (int x = 0; x < NUM_FILAS; x++){
        printf("linea %d: ETQ %02x | ", x, tbl[x].ETQ);
        for (int n = TAM_LINEA - 1; n >= 0; n--){
            printf("%02x ",tbl[x].Data[n]);
        }
        printf("\n");
    }
    printf("\n-------------------------------------\n");
}
//esta funcion sirve para poder imprimir por pantalla todo el contenido de la cache
//mostrando a parte del contenido, tambien el numero de etiqueta y linea del contenido.
//representadno la etiqueta en hexadecimal y el contenido tambien en hexadecimal.
//representando el contenido de mayor a menso como pide el enunciado

void ParsearDireccion(unsigned int addr, int *ETQ, int *palabra, int *linea, int *bloque){
    *palabra = addr & 0xF;
    *linea = (addr >> 4) & 0x7;
    *ETQ = (addr >> 7) & 0x1F;
    *bloque = addr >> 4;
}
//se declaran las variables a utilizar, en este caso son punteros excepto addr
//lo que significa esta sintaxis es que el contenido del puntero x se iguala a los ultimos 4 digitos de la variable addr
// en cuanto a este simbolo >> es una movilizacion de ese numero de bits puestos hacia la derecha
//asignando asi el numero de bits correspondiendte segun el enunciado al contenido de cada puntero


void TratarFallo(T_CACHE_LINE *tbl, char *MRAM, int ETQ, int linea, int bloque){
    numfallos++;
    globaltime +=20;
    printf("cargando el bloque %02x en la linea %02x\n", bloque, linea);
    tbl[linea].ETQ = ETQ;
    int posicion = bloque * TAM_LINEA;
    for (int x = 0; x < TAM_LINEA; x++){
        tbl[linea].Data[x] = MRAM[posicion + x];
    }
}
//se declaran las variables segun el enunciado, aumentando el numero de fallos y el tiempoglobal
//luego dice el numeor de bloque y linea cargados en ese momento
//seleccionando la etiqueta de la linea actual e igualandolo a la etiqueta real de la cache
//luego se crea una variable donde se calcula la posicion del bloque en la ram, creando luego un bucle para copiar el contenido de 
//lo que hay en esa posicion de la ram.

int main(void){
    T_CACHE_LINE CACHE[NUM_FILAS];  //declaracion de la cache 
    unsigned char VRAM[TAM_RAM];    //ram virtualizada 
    char texto[120];    //contenido de la cache
    int posicion_texto = 0;
    FILE *fram = fopen("CONTENTS_RAM.bin", "rb");   //se abre el archivo en binario en modo lectura
    size_t leidos = fread(VRAM, 1, TAM_RAM, fram);  //se leen los 4096 bytes y se almacenan en en VRAM
    fclose(fram);
//se cierra el fichero de lectura
    FILE *facc = fopen("accesos_memoria.txt", "r"); //se abre en el fichero en modo lectura normal

    LimpiarCACHE(CACHE);    //se limpia la cache inicializandola en los valores del enunciado
    texto[0] = "\0";    //inicializacion del texto a 0
    posicion_texto = 0;
    int numero_accesos = 0; //contador de acceso
    unsigned int addr;  //variable de almacenamiento de cada direccion de la cache

    while (fscanf(facc, "%x", &addr) == 1){ //se crea el bucle que procesara las direcciones de memoria leidas
        int ETQ, palabra, linea, bloque;    //se crean las variables donde se almacenaran los datos
        ParsearDireccion(addr, &ETQ, &palabra, &linea, &bloque);    //se parsean con la anterior funcion
        numero_accesos++;
        globaltime++;       //se aumenta el numero de accesos por cada bucle y tambien la variable globaltime como se dice en el enunciado


        if (CACHE[linea].ETQ != ETQ) {
            printf("T: %d, Fallo de CACHE %d, ADDR %04X Label %X linea %02X palabra %02X bloque %02X\n",
            globaltime, numfallos + 1, addr, ETQ, linea, palabra, bloque);  //mensaje que pone el fallo 
            TratarFallo(CACHE, VRAM, ETQ, linea, bloque);   //se carga desde la ram el bloque correspondiente a la linea
        }
        else {
            unsigned char dato = CACHE[linea].Data[palabra];    //se recuperoa el dato desde la cache
            printf("T: %d, Acierto de CACHE, ADDR %04X Label %X linea %02X palabra %02X DATO %02X\n", 
                globaltime, addr, ETQ, linea, palabra, dato);
        }   //se muestra el mensaje de aciertos 
        if (posicion_texto < 100) { //se a;ade el byte leido como caracter
            unsigned char dato = CACHE[linea].Data[palabra];
            texto[posicion_texto++] = (char) dato;
            texto[posicion_texto] = '\0';   
        }

        VolcarCACHE(CACHE); //muestra por pantalla el estado de la cache despues de cada acceso
        sleep(1);   //pausita de 1 sec 

    }

    fclose(facc);   //se cierra la conexion con el fichero de accesos

    if (numero_accesos > 0) {   //calculo de las estadisticas a mostrar
        double tiempo_medio = (double)globaltime / (double)numero_accesos;
        printf("\ntotal de accesos: %d\n", numero_accesos);
        printf("total de fallos de CACHE: %d\n", numfallos);
        printf("tiempo total: %d\n", globaltime);
        printf("tiempo medio de acceso: %.2f\n", tiempo_medio);
    }

    printf("texto leido desde la cache: \"%s\"\n", texto);  //se imprime la frase guardada

    FILE *fout = fopen("CONTENTS_CACHE.bin", "wb"); //se abre la conexion con un fichero binario en modo escritura 

    for (int i = 0; i < NUM_FILAS; i++) {       //se crea el fichero con los bytes correspondientes.
        fwrite(CACHE[i].Data, 1, TAM_LINEA, fout);
    }

    fclose(fout);       //cierre de conexion

    return 0;
}
    




