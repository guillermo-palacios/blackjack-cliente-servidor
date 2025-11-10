# ♠️ Servidor de BlackJack Multicliente en C (Sockets + Select)

Este proyecto es una aplicación de **arquitectura Cliente-Servidor** completa, escrita en C, que implementa el juego de BlackJack para múltiples jugadores.

El núcleo del proyecto es un **servidor de E/S no bloqueante** que utiliza la función **`select()`** para gestionar múltiples conexiones de clientes de forma concurrente en un **único hilo**. Esto permite al servidor manejar el estado de numerosas partidas y usuarios de manera eficiente sin necesidad de multiproceso (fork) o multihilo (pthreads).

## 🏛️ Arquitectura y Funcionamiento

* **Servidor (`ServidorBlackJack.c`):**
    * **Multiplexación de E/S:** Utiliza `select()` para monitorizar el socket principal (para nuevas conexiones) y todos los sockets de clientes conectados simultáneamente.
    * **Máquina de Estados:** Mantiene el estado de cada cliente (`NO_AUTENTICADO`, `AUTENTICADO`, `EN_PARTIDA`) para gestionar el flujo del juego.
    * **Gestión de Partidas:** Maneja un *lobby* de espera (`agregarAEspera`) que empareja a los jugadores de dos en dos e inicializa una nueva partida (`iniciarPartida`).
    * **Lógica de Juego:** Actúa como el "crupier", gestionando las cartas, turnos y puntuaciones (`manejarPedirCarta`, `manejarPlantarse`).
    * **Persistencia:** Almacena y valida las credenciales de los usuarios en un fichero plano (`usuarios.txt`).

* **Cliente (`ClienteBlackJack.c`):**
    * Actúa como una terminal que también utiliza `select()` para manejar dos entradas a la vez: la **entrada del usuario** (teclado) y los **mensajes del servidor** (socket).
    * Envía los comandos de texto plano al servidor.

## 💬 Protocolo de Comunicación

El cliente y el servidor se comunican a través de un protocolo de texto simple basado en comandos, que incluye:

* **`REGISTRO -u <user> -p <pass>`**: Para crear un nuevo usuario.
* **`USUARIO <user>`** y **`PASSWORD <pass>`**: Para la autenticación.
* **`INICIAR-PARTIDA`**: Para entrar en el lobby de espera.
* **`PEDIR-CARTA`**: Para solicitar una carta durante el turno.
* **`PLANTARME`**: Para finalizar el turno y plantarse.
* **`SALIR`**: Para desconectar el cliente.

## 🛠️ Tecnologías Utilizadas

* **Lenguaje C** (Compilador `gcc`).
* **Programación de Red:** API de Sockets de Berkeley (TCP/IP).
* **Programación de Sistemas:** Multiplexación de E/S con `select()`.
* **Gestión de Ficheros:** Persistencia de datos con `FILE*` (`fopen`, `fscanf`, `fprintf`).

## 🏃 Cómo Compilar y Ejecutar

El proyecto debe ser compilado en un entorno Linux/Unix.

### 1. Prerrequisitos
Necesitarás `gcc` y `make` (o simplemente `gcc`).
```bash
sudo apt-get install build-essential gcc
```

### 2. Clonar el Repositorio
```bash
git clone [https://github.com/guillermo-palacios/blackjack-cliente-servidor.git](https://github.com/guillermo-palacios/blackjack-cliente-servidor.git)
cd blackjack-cliente-servidor
```

### 3. Crear Fichero de Usuarios
El servidor necesita que el fichero `usuarios.txt` exista.
```bash
touch usuarios.txt
```

### 4. Compilar Servidor y Cliente

Se deben compilar en terminales separadas.

**Para el Servidor:**
```bash
gcc -o ServidorBlackJack ServidorBlackJack.c -Wall
```
*(`-Wall` activa todas las advertencias, es una buena práctica)*

**Para el Cliente:**
```bash
gcc -o ClienteBlackJack ClienteBlackJack.c -Wall
```

### 5. Ejecutar

1.  **Ejecuta el Servidor** en una terminal:
    ```bash
    ./ServidorBlackJack
    ```
    *(Verás el mensaje "El servidor está esperando conexiones...")*

2.  **Ejecuta el Cliente** en *otra* terminal:
    ```bash
    ./ClienteBlackJack
    ```

3.  ¡Puedes abrir **múltiples terminales** y ejecutar `./ClienteBlackJack` en cada una para probar el *matchmaking*!