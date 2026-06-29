import com.sun.net.httpserver.HttpServer;
import com.sun.net.httpserver.HttpHandler;
import com.sun.net.httpserver.HttpExchange;
import java.io.IOException;
import java.io.OutputStream;
import java.net.InetSocketAddress;
import java.net.URI;

public class conintl {

    // Algoritmo matemático-gramatical nativo y corregido para castellano impecable
    public static String numeroALetras(int n) {
        if (n == 0) return "cero";

        String[] unidades = { "", "uno", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve", "diez", 
                              "once", "doce", "trece", "catorce", "quince", "dieciséis", "diecisiete", "dieciocho", "diecinueve" };
        String[] decenas = { "", "", "veinte", "treinta", "cuarenta", "cincuenta", "sesenta", "setenta", "ochenta", "noventa" };
        String[] centenas = { "", "ciento", "doscientos", "trescientos", "cuatrocientos", "quinientos", "seiscientos", "setecientos", "ochocientos", "novecientos" };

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
            // Posición 5 mapea correctamente "quinientos", 7 "setecientos", 9 "novecientos"
            return centenas[n / 100] + (residuo != 0 ? " " + numeroALetras(residuo) : "");
        }
        if (n == 1000) return "mil";
        if (n < 1000000) {
            int miles = n / 1000;
            int residuo = n % 1000;
            String prefijoMil = (miles == 1) ? "" : numeroALetras(miles) + " ";
            return prefijoMil + "mil" + (residuo != 0 ? " " + numeroALetras(residuo) : "");
        }

        return "Número fuera de rango";
    }

    public static void main(String[] args) throws IOException {
        HttpServer server = HttpServer.create(new InetSocketAddress(8002), 0);

        server.createContext("/conintl.java", new HttpHandler() {
            @Override
            public void handle(HttpExchange exchange) throws IOException {
                if (!"GET".equalsIgnoreCase(exchange.getRequestMethod())) {
                    exchange.sendResponseHeaders(405, -1);
                    return;
                }

                URI uri = exchange.getRequestURI();
                String query = uri.getQuery();
                String numeroStr = "10";

                if (query != null && query.contains("n=")) {
                    numeroStr = query.split("n=")[1].split("&")[0];
                }

                int numeroInt;
                try {
                    numeroInt = Integer.parseInt(numeroStr);
                } catch (NumberFormatException e) {
                    numeroInt = 10;
                }

                // Ejecución del algoritmo local estructurado
                String resultado = numeroALetras(numeroInt);

                byte[] responseBytes = resultado.getBytes("UTF-8");
                exchange.getResponseHeaders().set("Content-Type", "text/plain; charset=utf-8");
                exchange.sendResponseHeaders(200, responseBytes.length);
                OutputStream os = exchange.getResponseBody();
                os.write(responseBytes);
                os.close();
            }
        });

        server.setExecutor(null);
        server.start();
        System.out.println("Java Punto 3 activo en http://localhost:8002/conintl.java?n=10");
    }
}