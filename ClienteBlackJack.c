#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <arpa/inet.h>
#include <sys/select.h>

int main()
{

	/*----------------------------------------------------
		Descriptor del socket y buffer de datos
	-----------------------------------------------------*/
	int sd; //Descriptor del socket del cliente
	struct sockaddr_in sockname;    //Estructura que almacena la dirección del servidor (IP y puerto).
	char buffer[250];   //Buffer para almacenar los mensajes recibidos/enviados (de hasta 250 caracteres)
	socklen_t len_sockname; //Longitud de la estructura sockaddr_in.
	fd_set readfds, auxfds; //Estructuras de fd_set para manejar múltiples descriptores (entrada del teclado y socket).
	int salida; //Variable para controlar el número de descriptores listos con select()
	int fin = 0;    //Indicador para finalizar el programa.

	/* --------------------------------------------------
		Se abre el socket
	---------------------------------------------------*/
	sd = socket(AF_INET, SOCK_STREAM, 0);   //Se crea el socket con IPv4 y TCP
	if (sd == -1)
	{
		perror("No se puede abrir el socket cliente\n");
		exit(1);
	}

	/* ------------------------------------------------------------------
		Se rellenan los campos de la estructura con la IP del
		servidor y el puerto del servicio que solicitamos
	-------------------------------------------------------------------*/
	sockname.sin_family = AF_INET;  //Especifica que es un socket IPv4.
	sockname.sin_port = htons(2000);    //Se configura el puerto 2000 usando htons() para convertirlo a orden de red.
	sockname.sin_addr.s_addr = inet_addr("127.0.0.1");  //Se establece la dirección IP del servidor, en este caso es 127.0.0.1 (localhost).

	/* ------------------------------------------------------------------
		Se solicita la conexión con el servidor
	-------------------------------------------------------------------*/
	len_sockname = sizeof(sockname);

	if (connect(sd, (struct sockaddr *)&sockname, len_sockname) == -1)  //Se intenta conectar al servidor usando la función connect()
	{
		perror("Error de conexión");
		exit(1);
	}

	// Inicializamos las estructuras
	FD_ZERO(&auxfds);       //
	FD_ZERO(&readfds);      //  FD_ZERO() limpia los conjuntos de descriptores de archivo.

	FD_SET(0, &readfds);    //  FD_SET() añade los descriptores del teclado (0, entrada estándar) y el descriptor del socket (sd) al conjunto de readfds
	FD_SET(sd, &readfds);   //

	/* ------------------------------------------------------------------
		Se transmite la información
	-------------------------------------------------------------------*/
	do
	{
		auxfds = readfds;   //auxfds es una copia de readfds, ya que select() modifica el conjunto original.

		salida = select(sd + 1, &auxfds, NULL, NULL, NULL); // select() Monitorea múltiples descriptores para ver si están
                                                            // listos para alguna operación de entrada/salida. 
                                                            // Espera indefinidamente hasta que ocurra algo en sd o en la entrada estándar.

		// Tengo mensaje desde el servidor

		if (FD_ISSET(sd, &auxfds))  //verifica si el descriptor de archivo asociado al socket (sd) está listo para la lectura. 
		{

			bzero(buffer, sizeof(buffer));  // bzero() es una función que inicializa todos los bytes del array buffer a cero.
			recv(sd, buffer, sizeof(buffer), 0);    //Esta función recibe datos desde el servidor a través del socket sd y los almacena en el buffer.

			printf("\n%s\n", buffer);   //Se imprime el mensaje

			if (strcmp(buffer, "Demasiados clientes conectados\n") == 0)    //Compruebo si el servidor me ha enviado dicho mensaje
				fin = 1;

			if (strcmp(buffer, "Desconexión servidor\n") == 0)  // "
				fin = 1;
		}
		else
		{

			// He introducido información por teclado
			if (FD_ISSET(0, &auxfds))   //verifica si se ha detectado actividad en el descriptor de archivo asociado con la entrada estándar (stdin)~(Teclado)
			{
				bzero(buffer, sizeof(buffer));  //Limpia el buffer

				fgets(buffer, sizeof(buffer), stdin);   //Almacena la entrada por teclado en el buffer

				if (strcmp(buffer, "SALIR\n") == 0) //Si el mensaje es SALIR, sale
				{
					fin = 1;
				}

				send(sd, buffer, sizeof(buffer), 0);    //Envia el mensaje al servidor
			}
		}

	} while (fin == 0);

	close(sd);  //Cierre del socket

	return 0;
}
