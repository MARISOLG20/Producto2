import com.sun.net.httpserver.HttpServer;
import com.sun.net.httpserver.HttpHandler;
import com.sun.net.httpserver.HttpExchange;
import java.io.IOException;
import java.io.OutputStream;
import java.net.InetSocketAddress;
import java.net.URI;
import java.net.http.HttpClient;
import java.net.http.HttpRequest;
import java.net.http.HttpResponse;

public class clisoap1 {
    public static void main(String[] args) throws IOException {
        // Obliga al entorno de Java a priorizar IPv4 para evitar congelamiento de red (ETIMEDOUT)
        System.setProperty("java.net.preferIPv4Stack", "true");

        HttpServer server = HttpServer.create(new InetSocketAddress(8000), 0);
        
        // Mapeo estricto de la ruta con la extensión solicitada
        server.createContext("/clisoap1.java", new HttpHandler() {
            @Override
            public void handle(HttpExchange exchange) throws IOException {
                if (!"GET".equalsIgnoreCase(exchange.getRequestMethod())) {
                    exchange.sendResponseHeaders(405, -1);
                    return;
                }

                URI uri = exchange.getRequestURI();
                String query = uri.getQuery();
                String numero = "10";

                if (query != null && query.contains("n=")) {
                    numero = query.split("n=")[1].split("&")[0];
                }

                // 1. Construcción del Sobre XML SOAP 1.1
                String envelope = "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n" +
                        "<soap:Envelope xmlns:soap=\"http://schemas.xmlsoap.org/soap/envelope/\">\n" +
                        "  <soap:Body>\n" +
                        "    <NumberToWords xmlns=\"http://www.dataaccess.com/webservicesserver/\">\n" +
                        "      <ubiNum>" + numero + "</ubiNum>\n" +
                        "    </NumberToWords>\n" +
                        "  </soap:Body>\n" +
                        "</soap:Envelope>";

                String resultadoEn = "Error: Respuesta inválida.";

                try {
                    // 2. Transmisión síncrona real por internet mediante HttpClient nativo
                    HttpClient client = HttpClient.newHttpClient();
                    HttpRequest requestSoap = HttpRequest.newBuilder()
                            .uri(URI.create("https://www.dataaccess.com/webservicesserver/NumberConversion.wso"))
                            .header("Content-Type", "text/xml; charset=utf-8")
                            .POST(HttpRequest.BodyPublishers.ofString(envelope))
                            .build();

                    HttpResponse<String> responseSoap = client.send(requestSoap, HttpResponse.BodyHandlers.ofString());
                    String xmlResponse = responseSoap.body();

                    // 3. Extracción léxica del nodo XML SOAP
                    if (xmlResponse.contains("<m:NumberToWordsResult>")) {
                        int inicio = xmlResponse.indexOf("<m:NumberToWordsResult>") + 23;
                        int fin = xmlResponse.indexOf("</m:NumberToWordsResult>");
                        resultadoEn = xmlResponse.substring(inicio, fin).trim();
                    }
                } catch (Exception e) {
                    resultadoEn = "Error de red: " + e.getMessage();
                }

                // Enviar respuesta HTTP en texto plano UTF-8 a la web
                byte[] responseBytes = resultadoEn.getBytes("UTF-8");
                exchange.getResponseHeaders().set("Content-Type", "text/plain; charset=utf-8");
                exchange.sendResponseHeaders(200, responseBytes.length);
                OutputStream os = exchange.getResponseBody();
                os.write(responseBytes);
                os.close();
            }
        });

        server.setExecutor(null);
        server.start();
        System.out.println("Java Punto 1 activo en http://localhost:8000/clisoap1.java?n=10");
    }
}