#include <iostream>
#include <string>
#include <sstream>
#include <cstring>

#ifdef _WIN32
    #include <winsock2.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <unistd.h>
#endif

std::string numeroALetras(int n) {
    if (n == 0) return "cero";

    std::string unidades[] = { "", "uno", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve", "diez", 
                               "once", "doce", "trece", "catorce", "quince", "dieciséis", "diecisiete", "dieciocho", "diecinueve" };
    std::string decenas[] = { "", "", "veinte", "treinta", "cuarenta", "cincuenta", "sesenta", "setenta", "ochenta", "noventa" };
    std::string centenas[] = { "", "ciento", "doscientos", "trescientos", "cuatrocientos", "quinientos", "seiscientos", "setecientos", "ochocientos", "novecientos" };

    if (n < 20) return unidades[n];
    if (n < 30) {
        return (n == 20) ? "veinte" : "veinti" + unidades[n % 20];
    }
    if (n < 100) {
        int residuo = n % 10;
        return decenas[n / 10] + (residuo != 0 ? " y " + unidades[residuo] : "");
    }
    if (n == 100) return "cien";
    if (n < 1000) {
        int residuo = n % 100;
        return centenas[n / 100] + (residuo != 0 ? " " + numeroALetras(residuo) : "");
    }
    if (n == 1000) return "mil";
    if (n < 1000000) {
        int miles = n / 1000;
        int residuo = n % 1000;
        std::string prefijoMil = (miles == 1) ? "" : numeroALetras(miles) + " ";
        return prefijoMil + "mil" + (residuo != 0 ? " " + numeroALetras(residuo) : "");
    }

    return "Número fuera de rango";
}

int main() {
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));

    sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(8002);

    bind(server_fd, (sockaddr*)&address, sizeof(address));
    listen(server_fd, 3);

    std::cout << "C++ Punto 3 activo en http://localhost:8002/conintl.cpp?n=10" << std::endl;

    while (true) {
        int addrlen = sizeof(address);
        
        // 🌟 CORRECCIÓN DE CASTEO: int* para Windows, socklen_t* para Linux
#ifdef _WIN32
        int client_socket = accept(server_fd, (sockaddr*)&address, &addrlen);
#else
        int client_socket = accept(server_fd, (sockaddr*)&address, (socklen_t*)&addrlen);
#endif
        
        char buffer[2048] = {0};
#ifdef _WIN32
        recv(client_socket, buffer, 2048, 0);
#else
        read(client_socket, buffer, 2048);
#endif

        std::string peticion(buffer);
        if (peticion.find("GET /conintl.cpp") != std::string::npos) {
            std::string numeroStr = "10";
            size_t pos_n = peticion.find("n=");
            if (pos_n != std::string::npos) {
                size_t esp = peticion.find(" ", pos_n);
                size_t amp = peticion.find("&", pos_n);
                size_t fin = (amp < esp) ? amp : esp;
                numeroStr = peticion.substr(pos_n + 2, fin - (pos_n + 2));
            }

            int numeroInt = std::stoi(numeroStr);
            std::string resultado = numeroALetras(numeroInt);

            std::string respuesta_http = "HTTP/1.1 200 OK\r\nContent-Type: text/plain; charset=utf-8\r\n\r\n" + resultado;
#ifdef _WIN32
            send(client_socket, respuesta_http.c_str(), respuesta_http.length(), 0);
            closesocket(client_socket);
#else
            write(client_socket, respuesta_http.c_str(), respuesta_http.length());
            close(client_socket);
#endif
        } else {
            std::string error_404 = "HTTP/1.1 404 Not Found\r\nContent-Type: text/plain\r\n\r\nRuta no encontrada";
#ifdef _WIN32
            send(client_socket, error_404.c_str(), error_404.length(), 0);
            closesocket(client_socket);
#else
            write(client_socket, error_404.c_str(), error_404.length());
            close(client_socket);
#endif
        }
    }
    return 0;
}