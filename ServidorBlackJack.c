#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <time.h>
#include <arpa/inet.h>
#include <stdbool.h>
#include <sys/select.h>


#define MSG_SIZE 250
#define MAX_CLIENTS 30 // Máximo de 30 clientes
#define MAX_PARTIDAS 10 // Máximo de 10 partidas
#define NMBR_FCHRO "usuarios.txt"
#define NOMBRE_MAX 50

// Definir los posibles estados del jugador
#define NO_AUTENTICADO 0
#define AUTENTICADO 1
#define EN_PARTIDA 2

/*
 * El servidor ofrece el servicio de un chat
 */


//Definicion de jugador
typedef struct {
    char nombre[50];
    int socket;
} Jugador;


// Definición de cartas
typedef struct {
    char palo[10];
    int numero;
} Carta;

// Estructura para almacenar información de la partida
typedef struct {
    Jugador jugador1;  // Socket del jugador 1
    Jugador jugador2;  // Socket del jugador 2
    int puntosJ1;  // Puntos actuales del jugador 1
    int puntosJ2;  // Puntos actuales del jugador 2
    int plantadoJ1;  // Indica si el jugador 1 se ha plantado
    int plantadoJ2;  // Indica si el jugador 2 se ha plantado
    Carta cartasJ1[52];  // Cartas del jugador 1
    Carta cartasJ2[52];  // Cartas del jugador 2
    int numCartasJ1;  // Número de cartas del jugador 1
    int numCartasJ2;  // Número de cartas del jugador 2
    int enJuego;
    int turnoActual; // 1 para jugador 1, 2 para jugador 2
} Partida;


Partida partidas[MAX_PARTIDAS]; // para manejar hasta 10 partidas
int esperaJugadores[MAX_PARTIDAS]; // para gestionar los jugadores en espera de cada partida
int partidaJugador[MAX_CLIENTS]; // para asociar a cada jugador con su partida
int estadoCliente[MAX_CLIENTS]; // guarda el estado de cada cliente
char nombresTemporales[MAX_CLIENTS][50];  // para guardar nombres temporales según su socket


void manejador(int signum);
void salirCliente(int socket, fd_set * readfds, int * numClientes, int arrayClientes[]);
void guardarUsuario(const char *usuario, const char *password);
int validarUsuario(const char *usuario, const char *password);
int existeUsuario(const char *usuario);

void iniciarPartida(int jugador1Socket, int jugador2Socket);
void repartirCartas(int jugador, Partida *partida);
bool cartaYaRepartida(Partida *partida, const char *palo, int numero);
int agregarAEspera(int clienteSocket);
int obtenerJugadorEspera(int jugador);
void manejarPlantarse(int jugadorSocket, Partida *partida, char *nombreJugador1, char *nombreJugador2);
int calcularPuntos(Carta *cartas, int numCartas);
void manejarPedirCarta(int jugadorSocket, Partida *partida);




int main ( )
{
  
	/*---------------------------------------------------- 
		Descriptor del socket y buffer de datos                
	-----------------------------------------------------*/
	int sd, new_sd; //sd socket del server; new_sd socket de cada cliente
	struct sockaddr_in sockname, from;  //Estructura sockaddr_in que guarda la dirección del servidor.
	char buffer[MSG_SIZE];
	socklen_t from_len;
    	fd_set readfds, auxfds;
   	 int salida;
   	 int arrayClientes[MAX_CLIENTS];    //Array que guarda los descriptores de los sockets de los clientes conectados.
    	int numClientes = 0;
   	 //contadores
    	int i,j,k;
	int recibidos;
   	 char identificador[MSG_SIZE];
    
    	int on, ret;


    //VARIABLES Registro de Usuario
    char usuarios[MAX_CLIENTS][50]; // Almacenar usuarios de cada cliente
    int autenticados[MAX_CLIENTS] = {0}; // Estados de autenticación: 0 = No autenticado, 1 = Autenticado
    int estadoAutenticacion[MAX_CLIENTS] = {0}; // 0 = Esperando usuario, 1 = Esperando contraseña
    
    //VARIABLES Para las cartas
    srand(time(NULL));


    
    
	/* --------------------------------------------------
		Se abre el socket 
	---------------------------------------------------*/
  	sd = socket (AF_INET, SOCK_STREAM, 0);          // Se crea el socket con el protocolo IPv4 y protocolo TCP
	if (sd == -1)
	{
		perror("No se puede abrir el socket cliente\n");
    		exit (1);	
	}
    
    	// Activaremos una propiedad del socket para permitir· que otros
    	// sockets puedan reutilizar cualquier puerto al que nos enlacemos.
    	// Esto permite· en protocolos como el TCP, poder ejecutar un
    	// mismo programa varias veces seguidas y enlazarlo siempre al
   	    // mismo puerto. De lo contrario habrÌa que esperar a que el puerto
    	// quedase disponible (TIME_WAIT en el caso de TCP)

    	on=1;
    	ret = setsockopt( sd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));   /* Configura opciones del socket 
        
        - sd = socket ;
        - SOL_SOCKET = nivel, se usa este para indicar opciones relacionadas con el propio socket ;
        - SO_REUSEADDR = opcion especifica que deseas configurar, se usa este para reutilizar ese puerto inmediatamente sin esperar ;
        - &on = valor de la opcion, es 1 por lo que activamos la opcion SO_REUSEADOR, si fuese 0 lo desactivariamos ;
        - sizeof(on) = tamaño del valor, 

    */

	sockname.sin_family = AF_INET;  //Protocolo IPv4
	sockname.sin_port = htons(2000);    //Puerto que utilizaremos
	sockname.sin_addr.s_addr =  INADDR_ANY; 

	if (bind (sd, (struct sockaddr *) &sockname, sizeof (sockname)) == -1)  //Este comando enlaza el socket a la dirección y puerto configurados previamente.
	{
		perror("Error en la operación bind");
		exit(1);
	}
	

   	/*---------------------------------------------------------------------
		Del las peticiones que vamos a aceptar sólo necesitamos el 
		tamaño de su estructura, el resto de información (familia, puerto, 
		ip), nos la proporcionará el método que recibe las peticiones.
   	----------------------------------------------------------------------*/
	from_len = sizeof (from);

    //El servidor pasa a modo de escucha, esperando nuevas conexiones. El número 1 indica que acepta un cliente en la cola de conexión.

	if(listen(sd,1) == -1){ 
		perror("Error en la operación de listen");
		exit(1);
	}

	
    	printf("El servidor está esperando conexiones...\n");	//Inicializar los conjuntos fd_set
    	
	    FD_ZERO(&readfds);
    	FD_ZERO(&auxfds);
    	FD_SET(sd,&readfds);
    	FD_SET(0,&readfds);
    
   	
    	//Capturamos la señal SIGINT (Ctrl+c)
    	signal(SIGINT,manejador);
    
	/*-----------------------------------------------------------------------
		El servidor acepta una petición
	------------------------------------------------------------------------ */
	while(1){
            
            //Esperamos recibir mensajes de los clientes (nuevas conexiones o mensajes de los clientes ya conectados)
            
            auxfds = readfds;
            
            salida = select(FD_SETSIZE,&auxfds,NULL,NULL,NULL); //monitorizar múltiples descriptores de archivo simultáneamente, 
                                                                // esperando que alguno de ellos esté listo para leer, escribir o haya ocurrido un error. 
                                                                // Aquí, se monitorizan tanto el socket del servidor como los sockets de los clientes.
            
            if(salida > 0){ //Algún descriptor de archivo está listo para ser procesado.
                
                
                for(i=0; i<FD_SETSIZE; i++){    //recorre todos los descriptores de archivo monitorizados para verificar cuál de ellos tiene actividad
                    
                    //Buscamos el socket por el que se ha establecido la comunicación
                    if(FD_ISSET(i, &auxfds)) {
                        
                        // En el caso de recibir una nueva conexión
                        if( i == sd){   
                            if((new_sd = accept(sd, (struct sockaddr *)&from, &from_len)) == -1){
                                perror("Error aceptando peticiones");
                            }
                            else {
                                if(numClientes < MAX_CLIENTS){  
                                    arrayClientes[numClientes] = new_sd;    
                                    numClientes++;  
                                    FD_SET(new_sd,&readfds);

                                    // Mensaje de bienvenida
                                    strcpy(buffer, "+Ok. Usuario conectado\n");
                                    send(new_sd, buffer, strlen(buffer), 0);

                                    // Menú de Autenticación
                                    char *menuAutenticacion = (char *)malloc(350 * sizeof(char));
                                    if (menuAutenticacion == NULL) {
                                        perror("Error al reservar memoria para el menú de autenticación");
                                        exit(1);
                                    }
                                    bzero(menuAutenticacion, 350);
                                    strcat(menuAutenticacion, "=== Menú de Autenticación ===\n");
                                    strcat(menuAutenticacion, "1. Para iniciar sesión, introduce: USUARIO <nombre_de_usuario>\n");
                                    strcat(menuAutenticacion, "2. Para registrarte, introduce: REGISTRO -u <nombre_de_usuario> -p <contraseña>\n");
                                    strcat(menuAutenticacion, "3. Para mensaje al servidor, introduce: MENSAJE <mensaje>\n");
                                    strcat(menuAutenticacion, "4. Para salir, introduce: SALIR\n");
                                    send(new_sd, menuAutenticacion, strlen(menuAutenticacion), 0);
                                    free(menuAutenticacion);
                                }
                                else {
                                    strcpy(buffer,"Demasiados clientes conectados\n");
                                    send(new_sd,buffer,strlen(buffer),0);
                                    close(new_sd);
                                }
                            }
                        }
                        else { 
                            bzero(buffer,sizeof(buffer));
                            recibidos = recv(i,buffer,sizeof(buffer),0);

                            if (recibidos > 0) {
                                if (!autenticados[i]) {
                                    if (estadoAutenticacion[i] == 0) {  
                                        // Procesamos el usuario
                                        if (strncmp(buffer, "USUARIO ", 8) == 0) {  
                                            sscanf(buffer + 8, "%s", usuarios[i]);
                                            if (existeUsuario(usuarios[i])) {
                                                strcpy(buffer, "+Ok. Usuario correcto.\n");
                                                send(i, buffer, strlen(buffer), 0);
                                                estadoAutenticacion[i] = 1;

                                                // Guardamos el nombre del usuario en nombresTemporales
                                                strncpy(nombresTemporales[i], usuarios[i], NOMBRE_MAX - 1);
                                                nombresTemporales[i][NOMBRE_MAX - 1] = '\0';

                                                // Menú de contraseña
                                                char menuPassword[] = 
                                                    "Introduce tu contraseña: PASSWORD <contraseña>\n";
                                                send(i, menuPassword, strlen(menuPassword), 0);
                                            } else {
                                                strcpy(buffer, "-Err. Usuario incorrecto.\n");
                                                send(i, buffer, strlen(buffer), 0);
                                            }
                                        }
                                        else if (strncmp(buffer, "REGISTRO -u ", 12) == 0) {
                                            char password[50];
                                            sscanf(buffer, "REGISTRO -u %s -p %s", usuarios[i], password);
                                            if (existeUsuario(usuarios[i])) {
                                                strcpy(buffer, "-Err. Usuario ya existe.\n");
                                                send(i, buffer, strlen(buffer), 0);
                                            } else {
                                                guardarUsuario(usuarios[i], password);
                                                strcpy(buffer, "+Ok. Usuario registrado.\n");
                                                send(i, buffer, strlen(buffer), 0);

                                                // Menú de inicio sesion
                                                char menuInicioSesion[] = 
                                                    "=== Menú de Inicio Sesion ===\n"
                                                    "Introduce tu usuario: USUARIO <usuario>\n";
                                                    "Introduce tu contraseña: PASSWORD <contraseña>\n";
                                                send(i, menuInicioSesion, strlen(menuInicioSesion), 0);
                                            }
                                        } 
                                        else if (strncmp(buffer, "MENSAJE ", 8) == 0) {
                                            printf("MENSAJE Cliente <%d>: %s\n", i, buffer + 8);
                                        }
                                    } 
                                    else if (estadoAutenticacion[i] == 1) {  
                                        // Procesamos la contraseña
                                        if (strncmp(buffer, "PASSWORD ", 9) == 0) {  
                                            char password[50];
                                            sscanf(buffer + 9, "%s", password);
                                            if (validarUsuario(usuarios[i], password)) {
                                                strcpy(buffer, "+Ok. Usuario validado.\n");
                                                send(i, buffer, strlen(buffer), 0);
                                                autenticados[i] = 1;  
                                                estadoCliente[i] = AUTENTICADO;

                                                // Menú de Juego
                                                char menuAutenticado[] = 
                                                    "=== Menú de Juego ===\n"
                                                    "1. Para iniciar una partida, introduce: INICIAR-PARTIDA\n";
                                                send(i, menuAutenticado, strlen(menuAutenticado), 0);
                                            } else {
                                                strcpy(buffer, "-Err. Error en la validación.\n");
                                                send(i, buffer, strlen(buffer), 0);
                                            }
                                        }
                                    }
                                } 
                                else {
                                    // Cliente autenticado: menú en partida
                                    if (estadoCliente[i] == AUTENTICADO) {
                                        if (strcmp(buffer, "INICIAR-PARTIDA\n") == 0) {
                                            agregarAEspera(i);
                                            estadoCliente[i] = EN_PARTIDA;

                                            // Menú de Juego
                                                char menuPartida[] = 
                                                    "=== Menú de Partida ===\n"
                                                    "1. Para pedir una carta, introduce: PEDIR-CARTA\n"
                                                    "1. Para plantarte, introduce: PLANTARME\n";
                                                send(i, menuPartida, strlen(menuPartida), 0);
                                        } 
                                        else if (strncmp(buffer, "MENSAJE ", 8) == 0) {
                                            printf("MENSAJE Cliente <%d>: %s\n", i, buffer + 8);
                                        }
                                    } 
                                    else if (estadoCliente[i] == EN_PARTIDA) {
                                        // Menú de acciones dentro de partida
                                        if (strcmp(buffer, "PEDIR-CARTA\n") == 0) {
                                            manejarPedirCarta(i, &partidas[partidaJugador[i]]);
                                        } 
                                        else if (strcmp(buffer, "PLANTARME\n") == 0) {
                                            manejarPlantarse(i, &partidas[partidaJugador[i]], partidas[partidaJugador[i]].jugador1.nombre, partidas[partidaJugador[i]].jugador2.nombre);
                                            // Cambiar el estado del jugador para que pueda iniciar una nueva partida
                                            estadoCliente[i] = AUTENTICADO;
                                        } 
                                        else if (strncmp(buffer, "MENSAJE ", 8) == 0) {
                                            printf("MENSAJE Cliente <%d>: %s\n", i, buffer + 8);
                                        }
                                    }
                                }
                            } 
                            else if (recibidos == 0) { 
                                printf("El socket %d ha introducido ctrl+c\n", i);
                                autenticados[i] = 0;
                                salirCliente(i, &readfds, &numClientes, arrayClientes);
                            }
                        }



                    }
                }
            }
		}

	close(sd);
	return 0;
	
}

/*sprintf(identificador,"<%d>: %s",i,buffer);
                                    bzero(buffer,sizeof(buffer));

                                    strcpy(buffer,identificador);

                                    printf("%s\n", buffer);

                                    for(j=0; j<numClientes; j++)
                                        if(arrayClientes[j] != i)
                                            send(arrayClientes[j],buffer,sizeof(buffer),0);
*/

//----------------------------------------FUNCIONES---------------------------------------------



void salirCliente(int socket, fd_set * readfds, int * numClientes, int arrayClientes[]){
  
    char buffer[250];
    int j;
    
    close(socket);
    FD_CLR(socket,readfds);
    
    //Re-estructurar el array de clientes
    for (j = 0; j < (*numClientes) - 1; j++)
        if (arrayClientes[j] == socket)
            break;
    for (; j < (*numClientes) - 1; j++)
        (arrayClientes[j] = arrayClientes[j+1]);
    
    (*numClientes)--;
    
    bzero(buffer,sizeof(buffer));
    sprintf(buffer,"Desconexión del cliente <%d>",socket);
    
    for(j=0; j<(*numClientes); j++)
        if(arrayClientes[j] != socket)
            send(arrayClientes[j],buffer,sizeof(buffer),0);


}




void manejador(int signum) {
    printf("\nSe ha recibido la señal SIGINT\n");
    printf("Cerrando servidor...\n");
    exit(0); // Finaliza el programa correctamente
}




//Registramos un nuevo usuario al fichero
void guardarUsuario(const char *usuario, const char *password){
    
    FILE *file = fopen(NMBR_FCHRO, "a");
    if (!file) {
        printf("No se puede abrir el archivo de usuarios para escritura.\n");
        return;
    }
    fprintf(file, "%s %s\n", usuario, password);
    fclose(file);
}




//Validamos que un usuario es correcto
int validarUsuario(const char *usuario, const char *password){
    
    char usu[50], pas[50];

    FILE *file = fopen(NMBR_FCHRO, "r");
    if (!file) {
        printf("No se puede abrir el archivo de usuarios.\n");
        return -1;
    }

    while (fscanf(file, "%s %s", usu, pas) != EOF) {
        

        if(strcmp(usu,usuario)==0 && strcmp(pas,password)==0){
            fclose(file);
            return 1; // Usr válido
        }
    }
    
    fclose(file);
    return 0; // No válido
}




//Comprueba si ya existe el usuario
int existeUsuario(const char *usuario){
    
    char usu[50], pas[50];

    FILE *file = fopen(NMBR_FCHRO, "r");
    if (!file) {
        printf("No se puede abrir el archivo de usuarios.\n");
        return -1;
    }

    while (fscanf(file, "%s %s", usu, pas) != EOF) {

        if(strcmp(usu,usuario)==0){
            fclose(file);
            return 1; // Existe
        }
    }
    fclose(file);
    return 0; // No existe
}





// Función para el comando INICIAR-PARTIDA
void iniciarPartida(int jugador1Socket, int jugador2Socket) {
    // Buscar una partida vacía
    for (int i = 0; i < MAX_PARTIDAS; i++) {
        if (!partidas[i].enJuego) {
            // Inicializar la partida
            partidas[i].jugador1.socket = jugador1Socket;
            partidas[i].jugador2.socket = jugador2Socket;
            partidas[i].enJuego = 1;
            partidas[i].numCartasJ1 = 0;  // Inicializar el contador de cartas del jugador 1
            partidas[i].numCartasJ2 = 0;  // Inicializar el contador de cartas del jugador 2
            partidas[i].plantadoJ1 = 0;   // El jugador 1 no está plantado
            partidas[i].plantadoJ2 = 0;   // El jugador 2 no está plantado
            partidas[i].puntosJ1 = 0;     // Inicializar los puntos del jugador 1
            partidas[i].puntosJ2 = 0;     // Inicializar los puntos del jugador 2
            partidas[i].turnoActual = 1;  // El jugador 1 empieza el turno

            // Asignar la partida a los jugadores
            partidaJugador[jugador1Socket] = i;  
            partidaJugador[jugador2Socket] = i;

            // Asignar nombres desde el arreglo temporal
            strcpy(partidas[i].jugador1.nombre, nombresTemporales[jugador1Socket]);
            strcpy(partidas[i].jugador2.nombre, nombresTemporales[jugador2Socket]);

            // Repartir cartas para los dos jugadores
            repartirCartas(1, &partidas[i]);  // Repartir cartas para el jugador 1
            repartirCartas(1, &partidas[i]);  // Repartir cartas para el jugador 1
            repartirCartas(2, &partidas[i]);  // Repartir cartas para el jugador 2
            repartirCartas(2, &partidas[i]);  // Repartir cartas para el jugador 2

            // Enviar información a los jugadores
            char buffer[MSG_SIZE];

            // Mensaje para el jugador 1
            snprintf(buffer, sizeof(buffer), "+Ok. Empieza la partida. TUS-CARTAS: [%s,%d] [%s,%d]. OPONENTE: [%s,%d]\n",
                     partidas[i].cartasJ1[0].palo, partidas[i].cartasJ1[0].numero,
                     partidas[i].cartasJ1[1].palo, partidas[i].cartasJ1[1].numero,
                     partidas[i].cartasJ2[0].palo, partidas[i].cartasJ2[0].numero);
            send(jugador1Socket, buffer, sizeof(buffer), 0);

            // Mensaje para el jugador 2
            snprintf(buffer, sizeof(buffer), "+Ok. Empieza la partida. TUS-CARTAS: [%s,%d] [%s,%d]. OPONENTE: [%s,%d]\n",
                     partidas[i].cartasJ2[0].palo, partidas[i].cartasJ2[0].numero,
                     partidas[i].cartasJ2[1].palo, partidas[i].cartasJ2[1].numero,
                     partidas[i].cartasJ1[0].palo, partidas[i].cartasJ1[0].numero);
            send(jugador2Socket, buffer, sizeof(buffer), 0);



            // Notificar a los jugadores sobre el turno
            bzero(buffer,sizeof(buffer));
            snprintf(buffer, sizeof(buffer), "Turno de %s, espera tu turno.\n", partidas[i].jugador1.nombre);
            send(jugador2Socket, buffer, sizeof(buffer), 0);

            bzero(buffer,sizeof(buffer));
            snprintf(buffer,sizeof(buffer),"Es tu turno, escribe PEDIR-CARTA o PLANTARME.\n");
            send(jugador1Socket, buffer, strlen(buffer), 0);

            

            break;
        }
    }
}




// Función para repartir cartas a un jugador en una partida (sirve para repartir las 2 iniciales o más)
void repartirCartas(int jugador, Partida *partida) {
    const char *palos[4] = {"Picas", "Diamantes", "Corazones", "Tréboles"};
    int numPalos = 4;
    Carta *cartas;
    int *numCartas;

    // Asignar las cartas y el contador de acuerdo al jugador
    if (jugador == 1) {
        cartas = partida->cartasJ1;
        numCartas = &partida->numCartasJ1;
    } else {
        cartas = partida->cartasJ2;
        numCartas = &partida->numCartasJ2;
    }

    // Repartir una carta (ya sea al inicio o cuando pidan una adicional)
    int paloIndex;
    int numero;
    bool cartaValida = false;

    // Bucle para encontrar una carta no repetida
    while (!cartaValida) {
        // Generar un palo y un número aleatorio
        paloIndex = rand() % numPalos;
        numero = (rand() % 13) + 1;

        // Verificar si la carta ya fue repartida en la partida
        if (!cartaYaRepartida(partida, palos[paloIndex], numero)) {
            cartaValida = true;  // La carta es válida si no está repetida
        }
    }

    // Asignar la carta una vez que es válida
    strcpy(cartas[*numCartas].palo, palos[paloIndex]);
    cartas[*numCartas].numero = numero;

    // Incrementar el número de cartas del jugador
    (*numCartas)++;
}




// Función para verificar si la carta ya fue repartida en la partida
bool cartaYaRepartida(Partida *partida, const char *palo, int numero) {
    // Revisar cartas del jugador 1
    for (int i = 0; i < partida->numCartasJ1; i++) {
        if (partida->cartasJ1[i].numero == numero && strcmp(partida->cartasJ1[i].palo, palo) == 0) {
            return true;
        }
    }

    // Revisar cartas del jugador 2
    for (int i = 0; i < partida->numCartasJ2; i++) {
        if (partida->cartasJ2[i].numero == numero && strcmp(partida->cartasJ2[i].palo, palo) == 0) {
            return true;
        }
    }

    return false; // La carta no fue repartida
}




// Función para agregar a un jugador a la lista de espera
int agregarAEspera(int clienteSocket) {

    // Revisamos si ya está en la lista de espera
    for (int i = 0; i < MAX_PARTIDAS; i++) {
        if (esperaJugadores[i] == clienteSocket) {
            // El jugador ya está en espera
            char buffer[MSG_SIZE];
            sprintf(buffer, "-Err. Ya estás esperando otra partida.\n");
            send(clienteSocket, buffer, strlen(buffer), 0);
            return -1;
        }
    }

    // Buscar si hay algún jugador en espera para emparejarlo
    for (int i = 0; i < MAX_PARTIDAS; i++) {
        if (esperaJugadores[i] == 0) {
            // Encontramos una ranura libre en espera
            esperaJugadores[i] = clienteSocket;

            // Ver si hay otro jugador esperando para iniciar una partida
            for (int j = 0; j < MAX_PARTIDAS; j++) {
                if (j != i && esperaJugadores[j] != 0) {
                    // Emparejamos a ambos jugadores
                    iniciarPartida(esperaJugadores[i], esperaJugadores[j]);

                    // Resetear las entradas de espera
                    esperaJugadores[i] = 0;
                    esperaJugadores[j] = 0;

                    return 0; // Emparejado exitosamente
                }
            }

            // Si no hay otro jugador, el cliente queda en espera
            char buffer[MSG_SIZE];
            sprintf(buffer, "+Ok. Esperando otro jugador.\n");
            send(clienteSocket, buffer, strlen(buffer), 0);
            return 1; // Añadido a la espera, pero sin oponente todavía
        }
    }

    // Si llegamos aquí, significa que no hay espacio en la lista de espera
    char buffer[MSG_SIZE];
    sprintf(buffer, "-Err. No hay espacio para más jugadores en espera.\n");
    send(clienteSocket, buffer, strlen(buffer), 0);
    return -1; // No hay espacio en la espera
}




// Manejador para el comando PEDIR-CARTA
void manejarPedirCarta(int jugadorSocket, Partida *partida) {
    Carta *cartas;
    int *numCartas;
    char buffer[MSG_SIZE];

    // Verificar si es el turno del jugador
    if ((jugadorSocket == partida->jugador1.socket && partida->turnoActual != 1) ||
        (jugadorSocket == partida->jugador2.socket && partida->turnoActual != 2)) {
        snprintf(buffer, sizeof(buffer), "-Err. No es tu turno. Turno de %s, espera tu turno.\n",
                 (partida->turnoActual == 1) ? partida->jugador1.nombre : partida->jugador2.nombre);
        send(jugadorSocket, buffer, strlen(buffer), 0);
        return;
    }

    // Asignar las cartas correspondientes al jugador
    if (jugadorSocket == partida->jugador1.socket) {
        cartas = partida->cartasJ1;
        numCartas = &partida->numCartasJ1;
    } else {
        cartas = partida->cartasJ2;
        numCartas = &partida->numCartasJ2;
    }

    int puntos = calcularPuntos(cartas, *numCartas);
    
    // Verificar si el jugador ya ha excedido los 21 puntos
    if (puntos >= 21) {
        snprintf(buffer, sizeof(buffer), "-Err. Excedido el valor de 21 puntos.\n");
        send(jugadorSocket, buffer, strlen(buffer), 0);
        return;
    }

    // Repartir una nueva carta
    if(jugadorSocket == partida->jugador1.socket){
        repartirCartas(1, partida);
    }else{
        repartirCartas(2, partida);
    }

    // Enviar el mensaje con la nueva carta
    snprintf(buffer, sizeof(buffer), "+Ok. [%s,%d]\n", cartas[*numCartas - 1].palo, cartas[*numCartas - 1].numero);
    send(jugadorSocket, buffer, strlen(buffer), 0);
    
    // Volver a calcular los puntos después de recibir la nueva carta
    puntos = calcularPuntos(cartas, *numCartas);
    if (puntos > 21) {
        snprintf(buffer, sizeof(buffer), "-Err. Excedido el valor de 21 puntos.\n");
        send(jugadorSocket, buffer, strlen(buffer), 0);
    }

    // Cambiar el turno al otro jugador
    if (partida->turnoActual == 1) {
        partida->turnoActual = 2;
    } else {
        partida->turnoActual = 1;
    }

    // Notificar a ambos jugadores sobre el nuevo turno
    snprintf(buffer, sizeof(buffer), "Es tu turno, escriba PEDIR-CARTA o PLANTARME.\n");
    send((partida->turnoActual == 1) ? partida->jugador1.socket : partida->jugador2.socket, buffer, strlen(buffer), 0);

    snprintf(buffer, sizeof(buffer), "Turno de %s, espera tu turno.\n", 
             (partida->turnoActual == 1) ? partida->jugador1.nombre : partida->jugador2.nombre);
    send((partida->turnoActual == 1) ? partida->jugador2.socket : partida->jugador1.socket, buffer, strlen(buffer), 0);
}




// Función para calcular el total de puntos de las cartas de un jugador
int calcularPuntos(Carta *cartas, int numCartas) {
    int puntos = 0;
    int ases = 0;
    
    for (int i = 0; i < numCartas; i++) {
        int valor = cartas[i].numero;
        if (valor >= 11 && valor <= 13) {  // J, Q, K valen 10 puntos
            valor = 10;
        } else if (valor == 1) {  // El As puede valer 1 o 11
            ases++;
            valor = 11;
        }
        puntos += valor;
    }

    // Ajustar el valor de los ases si el jugador excede 21 puntos
    while (puntos > 21 && ases > 0) {
        puntos -= 10;
        ases--;
    }
    
    return puntos;
}




// Función para la funcionalidad PLANTARSE
void manejarPlantarse(int jugadorSocket, Partida *partida, char *nombreJugador1, char *nombreJugador2) {
    char buffer[MSG_SIZE];

    // Verificar si es el turno del jugador
    if ((jugadorSocket == partida->jugador1.socket && partida->turnoActual != 1) ||
        (jugadorSocket == partida->jugador2.socket && partida->turnoActual != 2)) {
        snprintf(buffer, sizeof(buffer), "-Err. No es tu turno. Turno de %s, espera tu turno.\n",
                 (partida->turnoActual == 1) ? partida->jugador1.nombre : partida->jugador2.nombre);
        send(jugadorSocket, buffer, strlen(buffer), 0);
        return;
    }

    // Verificar qué jugador se ha plantado
    if (jugadorSocket == partida->jugador1.socket) {
        partida->plantadoJ1 = 1;
    } else {
        partida->plantadoJ2 = 1;
    }

    // Verificar si ambos jugadores ya se han plantado
    if (partida->plantadoJ1 && partida->plantadoJ2) {
        // Calcular los puntos finales
        int puntosJ1 = calcularPuntos(partida->cartasJ1, partida->numCartasJ1);
        int puntosJ2 = calcularPuntos(partida->cartasJ2, partida->numCartasJ2);

        // Actualizar los puntos en la estructura de la partida
        partida->puntosJ1 = puntosJ1;
        partida->puntosJ2 = puntosJ2;

        // Verificar si ambos se han pasado
        if (puntosJ1 > 21 && puntosJ2 > 21) {
            snprintf(buffer, sizeof(buffer), "+Ok. No hay ganadores.\n");
        }
        // Verificar si hay empate
        else if (puntosJ1 <= 21 && puntosJ2 <= 21 && puntosJ1 == puntosJ2) {
            snprintf(buffer, sizeof(buffer), "+Ok. Jugador %s y Jugador %s habéis empatado la partida.\n", nombreJugador1, nombreJugador2);
        }
        // Verificar ganador
        else {
            if (puntosJ1 <= 21 && (puntosJ1 > puntosJ2 || puntosJ2 > 21)) {
                snprintf(buffer, sizeof(buffer), "+Ok. Jugador %s ha ganado la partida.\n", nombreJugador1);
            } else {
                snprintf(buffer, sizeof(buffer), "+Ok. Jugador %s ha ganado la partida.\n", nombreJugador2);
            }
        }

        // Enviar el resultado a ambos jugadores
        send(partida->jugador1.socket, buffer, strlen(buffer), 0);
        send(partida->jugador2.socket, buffer, strlen(buffer), 0);
    } 
    // Si sólo un jugador se ha plantado
    else {
        snprintf(buffer, sizeof(buffer), "+Ok. Esperando que finalice el otro jugador.\n");
        send(jugadorSocket, buffer, strlen(buffer), 0);

        // Cambiar el turno al otro jugador si no se ha plantado
        if (partida->turnoActual == 1 && !partida->plantadoJ2) {
            partida->turnoActual = 2;
        } else if (partida->turnoActual == 2 && !partida->plantadoJ1) {
            partida->turnoActual = 1;
        }

        // Notificar al otro jugador que es su turno
        snprintf(buffer, sizeof(buffer), "Es tu turno, escriba PEDIR-CARTA o PLANTARME.\n");
        send((partida->turnoActual == 1) ? partida->jugador1.socket : partida->jugador2.socket, buffer, strlen(buffer), 0);

        // Notificar al jugador que se plantó que debe esperar
        snprintf(buffer, sizeof(buffer), "Turno de %s, espera tu turno.\n", 
                 (partida->turnoActual == 1) ? partida->jugador1.nombre : partida->jugador2.nombre);
        send((partida->turnoActual == 1) ? partida->jugador2.socket : partida->jugador1.socket, buffer, strlen(buffer), 0);
    }
}
