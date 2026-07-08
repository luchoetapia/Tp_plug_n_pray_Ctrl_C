#include "socket.h"
#include <errno.h>


int iniciar_servidor(char* puerto) {
    struct addrinfo hints, *servinfo, *p;
    int socket_servidor = -1;
    int rc;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    if ((rc = getaddrinfo(NULL, puerto, &hints, &servinfo)) != 0) {
        fprintf(stderr, "iniciar_servidor: getaddrinfo(puerto=%s): %s\n",
                puerto ? puerto : "(null)", gai_strerror(rc));
        return -1;
    }

    int bindeado = 0;
    for (p = servinfo; p != NULL; p = p->ai_next) {
        socket_servidor = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (socket_servidor == -1) continue;

        int activado = 1;
        setsockopt(socket_servidor, SOL_SOCKET, SO_REUSEADDR, &activado, sizeof(activado));

        if (bind(socket_servidor, p->ai_addr, p->ai_addrlen) == 0) { bindeado = 1; break; }

        close(socket_servidor);
        socket_servidor = -1;
    }

    freeaddrinfo(servinfo);

    if (!bindeado) {
        fprintf(stderr, "iniciar_servidor: no se pudo bind al puerto %s: %s\n",
                puerto, strerror(errno));
        return -1;
    }

    if (listen(socket_servidor, SOMAXCONN) == -1) {
        fprintf(stderr, "iniciar_servidor: listen(puerto=%s): %s\n", puerto, strerror(errno));
        close(socket_servidor);
        return -1;
    }

    return socket_servidor;
}

int esperar_cliente(int socket_servidor) {
    return accept(socket_servidor, NULL, NULL);
}

int crear_conexion(char* ip, char* puerto) {
    struct addrinfo hints, *servinfo, *p;
    int socket_cliente;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    getaddrinfo(ip, puerto, &hints, &servinfo);

    for (p = servinfo; p != NULL; p = p->ai_next) {
        socket_cliente = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (socket_cliente == -1) continue;

        if (connect(socket_cliente, p->ai_addr, p->ai_addrlen) == 0) break;

        close(socket_cliente);
    }

    freeaddrinfo(servinfo);

    return socket_cliente;
}

void liberar_conexion(int socket_cliente) {
    close(socket_cliente);
}