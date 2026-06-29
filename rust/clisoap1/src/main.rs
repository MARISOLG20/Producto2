use tiny_http::{Server, Response};
use reqwest::blocking::Client;

fn main() {
    let server = Server::http("127.0.0.1:8000").unwrap();
    println!("Rust Punto 1 (SOAP Nativo) activo en http://127.0.0.1:8000/clisoap1.rs?n=10");

    let client = Client::new();

    for request in server.incoming_requests() {
        let url = request.url();

        if !url.starts_with("/clisoap1.rs") {
            let response = Response::from_string("Error 404").with_status_code(404);
            request.respond(response).unwrap();
            continue;
        }

        let numero = url.split("n=").nth(1).unwrap_or("10").split('&').next().unwrap_or("10");

        // Construcción limpia del sobre XML
        let envelope = format!(
            r#"<?xml version="1.0" encoding="utf-8"?>
            <soap:Envelope xmlns:soap="http://schemas.xmlsoap.org/soap/envelope/">
              <soap:Body>
                <NumberToWords xmlns="http://www.dataaccess.com/webservicesserver/">
                  <ubiNum>{}</ubiNum>
                </NumberToWords>
              </soap:Body>
            </soap:Envelope>"#, 
            numero
        );

        // Petición POST real y nativa de internet usando la librería reqwest
        let respuesta_red = client.post("https://www.dataaccess.com/webservicesserver/NumberConversion.wso")
            .header("Content-Type", "text/xml; charset=utf-8")
            .body(envelope)
            .send();

        let resultado_en = match respuesta_red {
            Ok(res) => {
                let xml_response = res.text().unwrap_or_default();
                if xml_response.contains("<m:NumberToWordsResult>") {
                    let inicio = xml_response.find("<m:NumberToWordsResult>").unwrap() + 23;
                    let fin = xml_response.find("</m:NumberToWordsResult>").unwrap();
                    xml_response[inicio..fin].trim().to_string()
                } else {
                    "Error: El servidor SOAP no devolvió el nodo esperado.".to_string()
                }
            },
            Err(e) => format!("Error de conexión HTTP: {}", e)
        };

        let response = Response::from_string(resultado_en)
            .with_header(tiny_http::Header::from_bytes(&b"Content-Type"[..], &b"text/plain; charset=utf-8"[..]).unwrap());
        request.respond(response).unwrap();
    }
}