#include <iostream>
#include <string>
#include <sstream>
#include <cstring>
#include <fstream>

#ifdef _WIN32
    #include <winsock2.h>
    #pragma comment(lib, "ws2_32.lib")
    #define popen _popen
    #define pclose _pclose
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <unistd.h>
#endif

std::string ejecutar_curl(const std::string& comando) {
    std::string resultado = "";
    char buffer[256];
    FILE* pipe = popen(comando.c_str(), "r");
    if (!pipe) return "Error";
    while (fgets(buffer, sizeof(buffer), pipe) != NULL) {
        resultado += buffer;
    }
    pclose(pipe);
    return resultado;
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
    address.sin_port = htons(8000);

    bind(server_fd, (sockaddr*)&address, sizeof(address));
    listen(server_fd, 3);

    std::cout << "C++ Punto 1 activo en http://localhost:8000/clisoap1.cpp?n=10" << std::endl;

    while (true) {
        int addrlen = sizeof(address);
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
        if (peticion.find("GET /clisoap1.cpp") != std::string::npos) {
            std::string numero = "10";
            size_t pos_n = peticion.find("n=");
            if (pos_n != std::string::npos) {
                size_t esp = peticion.find(" ", pos_n);
                size_t amp = peticion.find("&", pos_n);
                size_t fin = (amp < esp) ? amp : esp;
                numero = peticion.substr(pos_n + 2, fin - (pos_n + 2));
            }

            std::string envelope = "<?xml version=\"1.0\" encoding=\"utf-8\"?><soap:Envelope xmlns:soap=\"http://schemas.xmlsoap.org/soap/envelope/\"><soap:Body><NumberToWords xmlns=\"http://www.dataaccess.com/webservicesserver/\"><ubiNum>" + numero + "</ubiNum></NumberToWords></soap:Body></soap:Envelope>";

            // Escribir el XML temporalmente para evitar problemas de escape de comillas en Windows
            std::ofstream xml_file("temp_soap1.xml");
            xml_file << envelope;
            xml_file.close();

            std::string comando = "curl -s -X POST https://www.dataaccess.com/webservicesserver/NumberConversion.wso -H \"Content-Type: text/xml; charset=utf-8\" -d @temp_soap1.xml";
            std::string xmlResponse = ejecutar_curl(comando);

            std::string resultadoEn = "Error: Respuesta inválida.";
            size_t inicio = xmlResponse.find("<m:NumberToWordsResult>");
            size_t fin = xmlResponse.find("</m:NumberToWordsResult>");
            if (inicio != std::string::npos && fin != std::string::npos) {
                resultadoEn = xmlResponse.substr(inicio + 23, fin - (inicio + 23));
            }

            std::string respuesta_http = "HTTP/1.1 200 OK\r\nContent-Type: text/plain; charset=utf-8\r\n\r\n" + resultadoEn;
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