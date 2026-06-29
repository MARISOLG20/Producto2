#include <iostream>
#include <string>
#include <sstream>
#include <cstring>
#include <algorithm>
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

// Función optimizada para capturar la respuesta del comando curl en consola
std::string ejecutar_comando_curl(const std::string& comando) {
    std::string resultado = "";
    char buffer[512];
    FILE* pipe = popen(comando.c_str(), "r");
    if (!pipe) return "";
    while (fgets(buffer, sizeof(buffer), pipe) != NULL) {
        resultado += buffer;
    }
    pclose(pipe);
    return resultado;
}

// Reemplazo manual de subcadenas seguro para C++ clásico
void corregir_palabras(std::string& str, const std::string& buscar, const std::string& reemplazar) {
    size_t pos = 0;
    while ((pos = str.find(buscar, pos)) != std::string::npos) {
         str.replace(pos, buscar.length(), reemplazar);
         pos += reemplazar.length();
    }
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
    address.sin_port = htons(8001); // Puerto estricto Punto 2

    bind(server_fd, (sockaddr*)&address, sizeof(address));
    listen(server_fd, 3);

    std::cout << "C++ Punto 2 activo en http://localhost:8001/clisoap2.cpp?n=10" << std::endl;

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
        if (peticion.find("GET /clisoap2.cpp") != std::string::npos) {
            std::string numero = "10";
            size_t pos_n = peticion.find("n=");
            if (pos_n != std::string::npos) {
                size_t esp = peticion.find(" ", pos_n);
                size_t amp = peticion.find("&", pos_n);
                size_t fin = (amp < esp) ? amp : esp;
                numero = peticion.substr(pos_n + 2, fin - (pos_n + 2));
            }

            // 1. GENERAR XML DE DATAACCESS
            std::string envelope = "<?xml version=\"1.0\" encoding=\"utf-8\"?><soap:Envelope xmlns:soap=\"http://schemas.xmlsoap.org/soap/envelope/\"><soap:Body><NumberToWords xmlns=\"http://www.dataaccess.com/webservicesserver/\"><ubiNum>" + numero + "</ubiNum></NumberToWords></soap:Body></soap:Envelope>";
            
            std::ofstream xml_file("temp_soap2.xml");
            xml_file << envelope;
            xml_file.close();

            // Consumir el servicio SOAP
            std::string comando_soap = "curl -s -X POST https://www.dataaccess.com/webservicesserver/NumberConversion.wso -H \"Content-Type: text/xml; charset=utf-8\" -d @temp_soap2.xml";
            std::string xmlResponse = ejecutar_comando_curl(comando_soap);

            std::string resultadoFinal = "Error al procesar.";

            size_t inicio = xmlResponse.find("<m:NumberToWordsResult>");
            size_t fin = xmlResponse.find("</m:NumberToWordsResult>");
            
            if (inicio != std::string::npos && fin != std::string::npos) {
                std::string textoIngles = xmlResponse.substr(inicio + 23, fin - (inicio + 23));
                
                // Formatear espacios para URL de internet
                corregir_palabras(textoIngles, " ", "%20");

                // 2. LLAMADA A LA API DE TRADUCCIÓN REAL (Desactivando compresión con --no-compressed)
                std::string comando_trad = "curl -s --no-compressed \"https://www.apertium.org/apy/translate?langpair=eng%7Cspa&q=" + textoIngles + "\"";
                std::string jsonResponse = ejecutar_comando_curl(comando_trad);

                // PARSEO DINÁMICO IMPECABLE DEL JSON
                size_t jsonInicio = jsonResponse.find("translatedText");
                if (jsonInicio != std::string::npos) {
                    // Avanzar después de la palabra clave hasta encontrar las comillas del texto
                    size_t dosPuntos = jsonResponse.find(":", jsonInicio);
                    size_t primerComilla = jsonResponse.find("\"", dosPuntos);
                    size_t ultimaComilla = jsonResponse.find("\"", primerComilla + 1);

                    if (primerComilla != std::string::npos && ultimaComilla != std::string::npos) {
                        resultadoFinal = jsonResponse.substr(primerComilla + 1, ultimaComilla - (primerComilla + 1));
                        
                        // Convertir a minúsculas
                        std::transform(resultadoFinal.begin(), resultadoFinal.end(), resultadoFinal.begin(), ::tolower);
                        
                        // FILTRO GRAMATICAL CERTIFICADO PARA ESPAÑOL
                        corregir_palabras(resultadoFinal, "cincocientos", "quinientos");
                        corregir_palabras(resultadoFinal, "sietecientos", "setecientos");
                        corregir_palabras(resultadoFinal, "nuevecientos", "novecientos");
                    }
                }
            }

            // Responder al navegador web
            std::string respuesta_http = "HTTP/1.1 200 OK\r\nContent-Type: text/plain; charset=utf-8\r\n\r\n" + resultadoFinal;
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