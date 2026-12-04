/*

Prova finale Algoritmi e Principi dell'Informatica 
Botti Matteo

Scelte implementative:
- Algoritmo di Dijkstra per ricerca dei cammini minimi in travel_cost
- Utilizzo di una cache a dimensione fissa che permetta di salvarmi i cammini minimi trovati, in modo da velocizzare il programma in caso di travel_cost ripetuti
- Salvataggio delle rotte aeree in un unico array allocato dinamicamente. Scelta per evitare di dichiarare un array di 5 rotte per ogni esagono al fine di diminuire la complessità spaziale
- Calcolo preventivo degli esagoni vicini in modo tale da ottimizzare la complessità temporale


*/


#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ROTTE 5
#define INF 1000000000                  //numero molto grande che simula l'infinito
#define DIM_CACHE 200

// Strutture dati per esagoni e rotte aeree

typedef struct {
    int costo_uscita_terra;             
    int numero_rotte_aeree_uscenti;     
    int prima_rotta_nella_lista;        // indice della prima rotta nella list di tutte le rotte aeree (-1 se nessuna)
} Esagono;

typedef struct {
    int destinazione;                   
    int costo_rotta;                    
    int rotta_successiva_nella_lista;   // indice della rotta successiva nella lista di tutte le rotte aeree
} RottaAerea;


// Variabili globali

int lunghezza_mappa = 0;
int altezza_mappa = 0;
int numero_totale_esagoni = 0;          // lunghezza * altezza mappa

Esagono *esagoni = NULL;                // puntatore all'inizio della lista di esagoni per linearizzazione

RottaAerea *rotteAeree = NULL;
int numero_totale_rotte = 0;
int numero_massimo_rotte = 0;           
int prima_rotta_aerea_libera = -1;      // indica quale sia il primo elemento dell'array delle rotte aeree ad essere stato liberato (cioè che prima conteneva una rotta aerea che poi è stata rimossa)



// Variabili e struct per Dijkstra

typedef struct {
    int indice;
    int distanza;
} ElementoHeap;

int *distanze = NULL;
int *visitati = NULL;

ElementoHeap *heap = NULL;
int dimensione_heap = 0;
int capacita_heap = 0;



// Variabili e struct per cache 

typedef struct {
    int sorgente;           
    int destinazione;       
    int distanza;           
    int valido;             // 1 -> valido. Serve per verifica che effettivamente ci sia salvato qualcosa in quello slot della cache e che magari non contiene invece un dato che era stato inserito casualmente durante l'inizializzazione
} ElementoCache;

ElementoCache cache[DIM_CACHE];
int posizione_successiva_cache = 0;



// Linearizzazione e de-linearizzazione degli esagoni, da coordinate in 2 dimensioni ad indice lineare e viceversa

int indice_lineare (int x, int y) {
    return y * lunghezza_mappa + x;
}

int coord_x_da_indice (int indice) {
    return indice % lunghezza_mappa;
}


int coord_y_da_indice (int indice) {
    return indice / lunghezza_mappa;
}



// Funzione per verifica della validità delle coordinate

int coordinate_valide (int x, int y) {
    if( x < 0 || x >= lunghezza_mappa) 
        return 0;
    
    if( y < 0 || y >= altezza_mappa)
        return 0;

    return 1;
}



// Mi salvo gli esagoni vicini in modo da non doverli calcolare ogni volta
// Mi salvo sia la quantità di vicini di ogni esagono sia quali siano i loro indici

int *numero_vicini = NULL;
int *esagoni_vicini = NULL;


// Dato in input un esagono restituisce il numero degli esagoni vicini e inserisce il loro indice lineare in un array

int calcola_esagoni_vicini(int x, int y, int indici_vicini[6]) {
    int n = 0;                  // numero di vicini   

    if ((y % 2) == 0) {
        
        // Riga pari (con enumerazione che inizia da zero)
        
        if (coordinate_valide(x + 1, y))
            indici_vicini[n++] = indice_lineare(x + 1, y);      // Est
        
        if (coordinate_valide(x - 1, y))     
            indici_vicini[n++] = indice_lineare(x - 1, y);      // Ovest
        
        if (coordinate_valide(x, y + 1)) 
            indici_vicini[n++] = indice_lineare(x, y + 1);      // Nord-Est
        
        if (coordinate_valide(x - 1, y + 1)) 
            indici_vicini[n++] = indice_lineare(x - 1, y + 1);  // Nord-Ovest
        
        if (coordinate_valide(x, y - 1)) 
            indici_vicini[n++] = indice_lineare(x, y - 1);      // Sud-Est
        
        if (coordinate_valide(x - 1, y - 1)) 
            indici_vicini[n++] = indice_lineare(x - 1, y - 1);  // Sud-Ovest

    
    } else {
        
        // Riga dispari
        
        if (coordinate_valide(x + 1, y))     
            indici_vicini[n++] = indice_lineare(x + 1, y);      // Est
        
        if (coordinate_valide(x - 1, y))     
            indici_vicini[n++] = indice_lineare(x - 1, y);      // Ovest
        
        if (coordinate_valide(x + 1, y + 1)) 
            indici_vicini[n++] = indice_lineare(x + 1, y + 1);  // Nord-Est
        
        if (coordinate_valide(x, y + 1)) 
            indici_vicini[n++] = indice_lineare(x, y + 1);      // Nord-Ovest
        
        if (coordinate_valide(x + 1, y - 1)) 
            indici_vicini[n++] = indice_lineare(x + 1, y - 1);  // Sud-Est
        
        if (coordinate_valide(x, y - 1)) 
            indici_vicini[n++] = indice_lineare(x, y - 1);      // Sud-Ovest
    }
    
    return n;
}



// Cache

void cache_reset() {

    for (int i=0; i < DIM_CACHE; i++) {

        cache[i].valido = 0;

    }

    posizione_successiva_cache = 0;
}


int cerca_in_cache(int sorgente, int destinazione) {

    for (int i=0; i < DIM_CACHE; i++) {
        
        if(cache[i].sorgente == sorgente && cache[i].destinazione == destinazione && cache[i].valido == 1) {
            
            return cache[i].distanza;

        }

    }

    return -1;
}


void scrivi_in_cache(int sorgente, int destinazione, int distanza) {
    
    cache[posizione_successiva_cache].sorgente = sorgente;

    cache[posizione_successiva_cache].destinazione = destinazione;

    cache[posizione_successiva_cache].distanza = distanza;

    cache[posizione_successiva_cache].valido = 1;

    posizione_successiva_cache++;

    if(posizione_successiva_cache >= DIM_CACHE) 
        posizione_successiva_cache = 0;

}




// Gestione heap per Dijkstra

void allocazione_memoria_heap(int numero_elementi) {
    
    if (numero_elementi > capacita_heap) {

        capacita_heap = numero_elementi;
        heap = (ElementoHeap*)realloc(heap, (capacita_heap + 1) * sizeof(ElementoHeap));

    }
}

void scambia_elementi_heap(int i, int j){

    ElementoHeap t = heap[i];
    heap[i] = heap[j];
    heap[j] = t;
}


// Complessità O(log n)

void inserisci_in_heap(ElementoHeap nuovo_elemento) {
    
    if(dimensione_heap + 1 > capacita_heap) {
        
        int nuova_capacita;  
        nuova_capacita = capacita_heap * 2;
        allocazione_memoria_heap(nuova_capacita);

    }

    dimensione_heap++;
    heap[dimensione_heap] = nuovo_elemento;

    int indice, padre;

    for(indice=dimensione_heap; indice > 1; indice = padre) {
        
        padre = indice / 2;

        if(heap[padre].distanza > heap[indice].distanza)
            scambia_elementi_heap(padre, indice);
        else
            break;

    }

}


// Complessità O(log n)

ElementoHeap elemento_minimo_heap() {
    
    ElementoHeap elemento_minimo = heap[1];
    heap[1] = heap[dimensione_heap];
    dimensione_heap--;

    int indice = 1;

    while(1){
        int indice_figlio_sinistro = indice * 2;
        int indice_figlio_destro = indice_figlio_sinistro + 1;
        int indice_minimo = indice;

        if(indice_figlio_sinistro <= dimensione_heap && heap[indice_figlio_sinistro].distanza < heap[indice_minimo].distanza)
            indice_minimo = indice_figlio_sinistro;

        if(indice_figlio_destro <= dimensione_heap && heap[indice_figlio_destro].distanza < heap[indice_minimo].distanza)
            indice_minimo = indice_figlio_destro;

        if(indice_minimo == indice) 
            break;

        scambia_elementi_heap(indice, indice_minimo);

        indice = indice_minimo;

    }

    return elemento_minimo;

}

int heap_vuoto() {
    
    if(dimensione_heap == 0)
        return 1;

    return 0;
}



// Rotte aeree

void allocazione_memoria_rotte (int memoria_necessaria) {

    int nuovo_massimo;

    if(numero_massimo_rotte > 0)
        nuovo_massimo = numero_massimo_rotte;
    else
        nuovo_massimo = 1024;


    while(nuovo_massimo < memoria_necessaria)
        nuovo_massimo = nuovo_massimo * 2;


    rotteAeree = (RottaAerea*)realloc(rotteAeree, nuovo_massimo * sizeof(RottaAerea));

    numero_massimo_rotte = nuovo_massimo; 

}



int indice_nuova_rotta() {

    int indice;

    if(prima_rotta_aerea_libera >= 0) {
        indice = prima_rotta_aerea_libera;
        prima_rotta_aerea_libera = rotteAeree[indice].rotta_successiva_nella_lista;
        return indice;
    }


    if(numero_totale_rotte == numero_massimo_rotte) {
        allocazione_memoria_rotte(numero_totale_rotte + 1);
    }

    indice = numero_totale_rotte;
    numero_totale_rotte++;

    return indice;

}


void svuota_rotta(int indice) {
    rotteAeree[indice].rotta_successiva_nella_lista = prima_rotta_aerea_libera;
    prima_rotta_aerea_libera = indice;
}



int cerca_rotta (int sorgente, int destinazione, int *precedente) {
    int prec = -1;
    int indice_rotta = esagoni[sorgente].prima_rotta_nella_lista;

    while(indice_rotta != -1) {

        if(rotteAeree[indice_rotta].destinazione == destinazione) {
            if(precedente != NULL) {
                *precedente = prec;
            }

            return indice_rotta;

        }

        prec = indice_rotta;
        indice_rotta = rotteAeree[indice_rotta].rotta_successiva_nella_lista;

    }

    if(precedente != NULL) {
        *precedente = -1;
    }

    return -1;
}



int aggiungi_rotta (int sorgente, int destinazione, int distanza) {

    if (esagoni[sorgente].numero_rotte_aeree_uscenti >= MAX_ROTTE) 
        return 0;

    int ignora = 0;
    if(cerca_rotta(sorgente, destinazione, &ignora) != -1)
        return 0;


    int indice = indice_nuova_rotta();


    rotteAeree[indice].destinazione = destinazione;
    rotteAeree[indice].costo_rotta = distanza;
    rotteAeree[indice].rotta_successiva_nella_lista = esagoni[sorgente].prima_rotta_nella_lista;

    esagoni[sorgente].prima_rotta_nella_lista = indice;
    esagoni[sorgente].numero_rotte_aeree_uscenti++;


    return 1;
}



int rimuovi_rotta(int sorgente, int destinazione) {

    int precedente = -1;
    int indice = cerca_rotta (sorgente, destinazione, &precedente);

    if(indice == -1)
        return 0;

    int successiva = rotteAeree[indice].rotta_successiva_nella_lista;

    if(precedente == -1) {
        esagoni[sorgente].prima_rotta_nella_lista = successiva;
    } else {
        rotteAeree[precedente].rotta_successiva_nella_lista = successiva;
    }

    svuota_rotta(indice);

    if(esagoni[sorgente].numero_rotte_aeree_uscenti > 0) {
        esagoni[sorgente].numero_rotte_aeree_uscenti --;
    }

    return 1;
}





void reset () {

    free(esagoni);
    esagoni = NULL;

    free(rotteAeree);
    rotteAeree = NULL;
    numero_totale_rotte = 0;
    numero_massimo_rotte = 0;
    prima_rotta_aerea_libera = -1;

    free(distanze);
    distanze = NULL;

    free(visitati);
    visitati = NULL;

    free(heap);
    heap = NULL;
    dimensione_heap = 0;
    capacita_heap = 0;

    lunghezza_mappa = 0;
    altezza_mappa = 0;
    numero_totale_esagoni = 0;

    cache_reset();


    free(numero_vicini);
    numero_vicini = NULL;

    free(esagoni_vicini);
    esagoni_vicini = NULL;

}




// COMANDI 

// Inizializzazione della mappa


void init (int lunghezza, int altezza) {
    reset();

    if(lunghezza <= 0 || altezza <= 0) {
        puts ("OK");
        return;
    }

    lunghezza_mappa = lunghezza;
    altezza_mappa = altezza;
    numero_totale_esagoni = altezza_mappa * lunghezza_mappa;

    esagoni = (Esagono*)calloc(numero_totale_esagoni, sizeof(Esagono));
    distanze = (int*)malloc(numero_totale_esagoni * sizeof(int));
    visitati = (int*)malloc(numero_totale_esagoni * sizeof(int));


    numero_vicini = (int*)malloc(numero_totale_esagoni * sizeof(int));
    esagoni_vicini = (int*)malloc(numero_totale_esagoni * 6 * sizeof(int));


    int indice;

    for(indice = 0; indice < numero_totale_esagoni; indice++){

        esagoni[indice].costo_uscita_terra = 1;
        esagoni[indice].numero_rotte_aeree_uscenti = 0;
        esagoni[indice].prima_rotta_nella_lista = -1;
        distanze[indice] = INF;
        visitati[indice] = 0;

        int x = coord_x_da_indice(indice);
        int y = coord_y_da_indice(indice);
        int buffer[6];

        int n = calcola_esagoni_vicini(x, y, buffer);

        numero_vicini[indice] = n;

        int i;

        for(i = 0; i < n; i++){
            esagoni_vicini[indice * 6 + i] = buffer[i];
        }


    }

    allocazione_memoria_heap(512);

    cache_reset();

    puts("OK");
}



// Change Cost

void change_cost (int x, int y, int v, int r) {

    if(esagoni == NULL || !coordinate_valide(x, y) || r <= 0 || v < -10 || v > 10){

        puts("KO");
        return;
    }

    int n = 1024, testa = 0, coda = 0, frontiera = 0, anello = 0;

    int *visti = (int*)calloc(numero_totale_esagoni, sizeof(int));
    int *fila = (int*)malloc(n * sizeof(int));

    int sorgente = indice_lineare(x, y);
    visti[sorgente] = 1;

    fila[coda] = sorgente;
    coda++;

    if(coda == n) {

        n = n * 2;
        fila = (int*)realloc(fila, n * sizeof(int));

    }

    frontiera = coda;

    while(anello < r && testa < coda) {

        long double num = (long double)(r - anello)/r;
        
        long long delta;
        
        if (num >= 0) {
            
            if(v >= 0)
                delta = (long long)(v * num);
            else
                delta = (long long)(v * num - 1);
             
        }
        else          
            delta = 0;


        while (testa < frontiera) {

            int i = fila[testa];
            testa ++;


            // aggiornamento costo via terra

            int nuovo_costo = esagoni[i].costo_uscita_terra + (int)delta;
            if(nuovo_costo < 0)
                nuovo_costo = 0;

            if(nuovo_costo > 100)
                nuovo_costo = 100;

            esagoni[i].costo_uscita_terra = nuovo_costo;



            // aggiornamento costo rotte aeree uscenti

            int idx_rotta = esagoni[i].prima_rotta_nella_lista;

            while (idx_rotta != -1) {
                long long nuova_rotta = (long long)rotteAeree[idx_rotta].costo_rotta + delta;

                if(nuova_rotta < 0)
                    nuova_rotta = 0;

                rotteAeree[idx_rotta].costo_rotta = (int)nuova_rotta;
                idx_rotta = rotteAeree[idx_rotta].rotta_successiva_nella_lista;
            }



            // espansione 

            int base = i * 6, indice = 0;
            int num_v = numero_vicini[i];

            while(indice < num_v) {
                int k = esagoni_vicini[base + indice];

                if(visti[k] == 0) {
                    visti[k] = 1;
                    fila[coda] = k;
                    coda ++;

                    if(coda == n) {

                        n = n*2;
                        fila = (int*)realloc(fila, n * sizeof(int));
                    }
                }
                indice++;

            }

        }

        frontiera = coda;
        anello++;
    }

    free(visti);
    free(fila);

    cache_reset();

    puts("OK");

}



// Toggle Air Route

void toggle_air_route(int x1, int y1, int x2, int y2) {

    if(esagoni == NULL || !coordinate_valide(x1, y1) || !coordinate_valide(x2, y2)) {
        puts("KO");
        return;
    }

    int sorgente = indice_lineare(x1, y1);
    int destinazione = indice_lineare(x2, y2);

    if(rimuovi_rotta(sorgente, destinazione)) {
        
        cache_reset();

        puts("OK");
        return;
    }

    if(esagoni[sorgente].numero_rotte_aeree_uscenti >= MAX_ROTTE) {

        puts("KO");
        return;
    }

    long long somma = esagoni[sorgente].costo_uscita_terra;
    int n = 1;


    int t = esagoni[sorgente].prima_rotta_nella_lista;

    while(t != -1 ) {

        somma += rotteAeree[t].costo_rotta;
        n++;

        t = rotteAeree[t].rotta_successiva_nella_lista;

    }


    int costo = (int)(somma/n);

    if(!aggiungi_rotta(sorgente, destinazione, costo)){

        puts("KO");
        return;
    }


    cache_reset();

    puts("OK");
}



// Travel Cost

void travel_cost(int x1, int y1, int x2, int y2) {

    if(esagoni == NULL || !coordinate_valide(x1, y1) || !coordinate_valide(x2, y2)) {
        puts("-1");
        return;
    }

    if(x1==x2 && y1==y2) {
        puts ("0");
        return;
    }


    int sorgente = indice_lineare(x1, y1);
    int destinazione = indice_lineare(x2, y2);


    // Prima prova a cercare in cache

    int ris = cerca_in_cache(sorgente, destinazione);

    if(ris != -1) {

        if(ris == INF)
            puts("-1");
        else
            printf("%d\n", ris);

        return;
    } 



    // reset per Dijkstra

    int i = 0;
    while(i < numero_totale_esagoni) {
        distanze[i] = INF;
        visitati[i] = 0;
        i++;
    }

    distanze[sorgente] = 0;
    dimensione_heap = 0;

    int distanza_minima = INF;


    
    // Inserisci primo elemento in heap

    ElementoHeap e1, e2, e3;

    e1.indice = sorgente;
    e1.distanza = 0;
    inserisci_in_heap(e1);



    while(!heap_vuoto()) {

        e2 = elemento_minimo_heap();
        int indice = e2.indice, distanza = e2.distanza;

        if (visitati[indice] == 0 && distanze[indice] == distanza){
            
            visitati[indice] = 1;
        
            if(indice == destinazione){
                distanza_minima = distanza;
                break;
            }



            // Trovo costi via terra

            if(esagoni[indice].costo_uscita_terra > 0) {

                int somma = distanza + esagoni[indice].costo_uscita_terra;

                int num = numero_vicini[indice];
                int base = indice * 6;

                for(i=0; i < num; i++){

                    int vicino = esagoni_vicini[base + i];

                    if(visitati[vicino] == 0) {

                            if(somma < distanze[vicino]){

                            distanze[vicino] = somma;

                            e3.indice = vicino;
                            e3.distanza = somma;

                            inserisci_in_heap(e3);
                        }

                    }
                }

            }


            // Trovo costi via aerea

            int t = esagoni[indice].prima_rotta_nella_lista;

            while(t != -1) {

                int destinazione_rotta = rotteAeree[t].destinazione;
                int costo_rotta = rotteAeree[t].costo_rotta;

                if(costo_rotta > 0) {

                    int nuova_somma = distanza + costo_rotta;

                    if(visitati[destinazione_rotta] == 0) {

                        if(nuova_somma < distanze[destinazione_rotta]){
                            
                            distanze[destinazione_rotta] = nuova_somma;

                            e3.indice = destinazione_rotta;
                            e3.distanza = nuova_somma;

                            inserisci_in_heap(e3);
                        }

                    }
                }

                t = rotteAeree[t].rotta_successiva_nella_lista;

            }
  
        }
    }

    scrivi_in_cache(sorgente, destinazione, distanza_minima);

    if(distanza_minima == INF)
        puts("-1");
    else 
        printf("%d\n", distanza_minima);
    
}




int main(void) {
    char comando[32];

    while (scanf("%s", comando) == 1) {

        if (strcmp(comando, "init") == 0) {

            if (scanf("%d %d", &lunghezza_mappa, &altezza_mappa) != 2) 
                break;
            
            init(lunghezza_mappa, altezza_mappa);
        
        }


        else if (strcmp(comando, "change_cost") == 0) {

            int x, y, v, r;
            
            if (scanf("%d %d %d %d", &x, &y, &v, &r) != 4) 
                break;
            
            if (esagoni == NULL) 
                puts("KO");
            else 
                change_cost(x, y, v, r);
        }


        else if (strcmp(comando, "toggle_air_route") == 0) {

            int x1, y1, x2, y2;
            
            if (scanf("%d %d %d %d", &x1, &y1, &x2, &y2) != 4) 
                break;
            
            if (esagoni == NULL) 
                puts("KO");
            else 
                toggle_air_route(x1, y1, x2, y2);
        }


        else if (strcmp(comando, "travel_cost") == 0) {

            int x1, y1, x2, y2;
            if (scanf("%d %d %d %d", &x1, &y1, &x2, &y2) != 4) 
                break;
            if (esagoni == NULL) 
                puts("-1");
            else 
                travel_cost(x1, y1, x2, y2);
        }

    }

    reset();
    return 0;
}

























