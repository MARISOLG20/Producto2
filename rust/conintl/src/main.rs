use tiny_http::{Server, Response};

// Algoritmo matemático-gramatical puro y local escrito en la base de Rust
fn numero_a_letras(n: u32) -> String {
    if n == 0 { return "cero".to_string(); }

    let unidades = ["", "uno", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve", "diez", 
                    "once", "doce", "trece", "catorce", "quince", "dieciséis", "diecisiete", "dieciocho", "diecinueve"];
    let decenas = ["", "", "veinte", "treinta", "cuarenta", "cincuenta", "sesenta", "setenta", "ochenta", "noventa"];
    let centenas = ["", "ciento", "doscientos", "trescientos", "cuatrocientos", "quinientos", "seiscientos", "setecientos", "ochocientos", "novecientos"];

    if n < 20 { return unidades[n as usize].to_string(); }
    if n < 30 { return if n == 20 { "veinte".to_string() } else { format!("veinti{}", unidades[(n % 20) as usize]) }; }
    if n < 100 {
        let residuo = n % 10;
        return format!("{}{}", decenas[(n / 10) as usize], if residuo != 0 { format!(" y {}", unidades[residuo as usize]) } else { "".to_string() });
    }
    if n == 100 { return "cien".to_string(); }
    if n < 1000 {
        let residuo = n % 100;
        return format!("{}{}", centenas[(n / 100) as usize], if residuo != 0 { format!(" {}", numero_a_letras(residuo)) } else { "".to_string() });
    }
    if n == 1000 { return "mil".to_string(); }
    if n < 1000000 {
        let miles = n / 1000;
        let residuo = n % 1000;
        let prefijo_mil = if miles == 1 { "".to_string() } else { format!("{} ", numero_a_letras(miles)) };
        return format!("{}mil{}", prefijo_mil, if residuo != 0 { format!(" {}", numero_a_letras(residuo)) } else { "".to_string() });
    }

    "Número fuera de rango".to_string()
}

fn main() {
    let server = Server::http("127.0.0.1:8002").unwrap();
    println!("Rust Punto 3 activo en http://127.0.0.1:8002/conintl.rs?n=10");

    for request in server.incoming_requests() {
        let url = request.url();

        if !url.starts_with("/conintl.rs") {
            let response = Response::from_string("Error 404: Ruta no encontrada").with_status_code(404);
            request.respond(response).unwrap();
            continue;
        }

        // Captura el parámetro de la URL, lo convierte a entero e invoca el algoritmo local
        let numero_str = url.split("n=").nth(1).unwrap_or("10").split('&').next().unwrap_or("10");
        let numero_int: u32 = numero_str.parse().unwrap_or(10);

        let resultado = numero_a_letras(numero_int);

        let response = Response::from_string(resultado)
            .with_header(tiny_http::Header::from_bytes(&b"Content-Type"[..], &b"text/plain; charset=utf-8"[..]).unwrap());
        request.respond(response).unwrap();
    }
}