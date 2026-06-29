import com.sun.net.httpserver.HttpServer;
import com.sun.net.httpserver.HttpHandler;
import com.sun.net.httpserver.HttpExchange;
import java.io.IOException;
import java.io.OutputStream;
import java.net.InetSocketAddress;
import java.net.URI;
import java.net.URLEncoder;
import java.net.http.HttpClient;
import java.net.http.HttpRequest;
import java.net.http.HttpResponse;
import java.nio.charset.StandardCharsets;

public class clisoap2 {
    public static void main(String[] args) throws IOException {
        System.setProperty("java.net.preferIPv4Stack", "true");
        HttpServer server = HttpServer.create(new InetSocketAddress(8001), 0);

        server.createContext("/clisoap2.java", new HttpHandler() {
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

                // --- ETAPA 1: OBTENER TEXTO EN INGLÉS DESDE SOAP ---
                String envelope = "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n" +
                        "<soap:Envelope xmlns:soap=\"http://schemas.xmlsoap.org/soap/envelope/\">\n" +
                        "  <soap:Body>\n" +
                        "    <NumberToWords xmlns=\"http://www.dataaccess.com/webservicesserver/\">\n" +
                        "      <ubiNum>" + numero + "</ubiNum>\n" +
                        "    </NumberToWords>\n" +
                        "  </soap:Body>\n" +
                        "</soap:Envelope>";

                String resultadoFinal = "Error al procesar.";

                try {
                    HttpClient client = HttpClient.newHttpClient();
                    HttpRequest requestSoap = HttpRequest.newBuilder()
                            .uri(URI.create("https://www.dataaccess.com/webservicesserver/NumberConversion.wso"))
                            .header("Content-Type", "text/xml; charset=utf-8")
                            .POST(HttpRequest.BodyPublishers.ofString(envelope))
                            .build();

                    HttpResponse<String> responseSoap = client.send(requestSoap, HttpResponse.BodyHandlers.ofString());
                    String xmlResponse = responseSoap.body();

                    if (xmlResponse.contains("<m:NumberToWordsResult>")) {
                        int inicio = xmlResponse.indexOf("<m:NumberToWordsResult>") + 23;
                        int fin = xmlResponse.indexOf("</m:NumberToWordsResult>");
                        String textoIngles = xmlResponse.substring(inicio, fin).trim();

                        // --- ETAPA 2: TRADUCCIÓN MEDIANTE API REAL (Apertium) ---
                        String textoUrl = URLEncoder.encode(textoIngles, StandardCharsets.UTF_8.toString());
                        String langPairUrl = URLEncoder.encode("eng|spa", StandardCharsets.UTF_8.toString());
                        
                        String urlTrad = "https://www.apertium.org/apy/translate?langpair=" + langPairUrl + "&q=" + textoUrl;

                        HttpRequest requestTrad = HttpRequest.newBuilder()
                                .uri(URI.create(urlTrad))
                                .header("User-Agent", "Java-SOAP-Client")
                                .GET()
                                .build();

                        HttpResponse<String> responseTrad = client.send(requestTrad, HttpResponse.BodyHandlers.ofString());
                        String jsonResponse = responseTrad.body();

                        // 🌟 PARSEO BLINDADO: Extrae "translatedText" de forma directa sin importar la estructura exterior del JSON
                        if (jsonResponse.contains("translatedText")) {
                            int jsonInicio = jsonResponse.indexOf("translatedText") + 14;
                            // Avanzar hasta encontrar el inicio real del texto (saltando comillas o dos puntos intermedios)
                            while (jsonInicio < jsonResponse.length() && 
                                   (jsonResponse.charAt(jsonInicio) == ':' || jsonResponse.charAt(jsonInicio) == '"' || jsonResponse.charAt(jsonInicio) == ' ')) {
                                jsonInicio++;
                            }
                            int jsonFin = jsonResponse.indexOf("\"", jsonInicio);
                            
                            if (jsonFin > jsonInicio) {
                                resultadoFinal = jsonResponse.substring(jsonInicio, jsonFin).trim().toLowerCase();
                                
                                // FILTRO ORTOGRÁFICO
                                resultadoFinal = resultadoFinal.replace("cincocientos", "quinientos");
                                resultadoFinal = resultadoFinal.replace("sietecientos", "setecientos");
                                resultadoFinal = resultadoFinal.replace("nuevecientos", "novecientos");
                            } else {
                                resultadoFinal = "Error: Fallo al delimitar la traducción dentro del JSON.";
                            }
                        } else {
                            resultadoFinal = "Error: La API no devolvió la propiedad 'translatedText'.";
                        }
                    } else {
                        resultadoFinal = "Error: El servidor SOAP no devolvió el nodo esperado.";
                    }
                } catch (Exception e) {
                    resultadoFinal = "Error de conexión: " + e.getMessage();
                }

                byte[] responseBytes = resultadoFinal.getBytes("UTF-8");
                exchange.getResponseHeaders().set("Content-Type", "text/plain; charset=utf-8");
                exchange.sendResponseHeaders(200, responseBytes.length);
                OutputStream os = exchange.getResponseBody();
                os.write(responseBytes);
                os.close();
            }
        });

        server.setExecutor(null);
        server.start();
        System.out.println("Java Punto 2 activo en http://localhost:8001/clisoap2.java?n=10");
    }
}