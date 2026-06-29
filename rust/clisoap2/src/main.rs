use tiny_http::{Server, Response};
use reqwest::blocking::Client;
use serde_json::Value;

fn main() {
    let server = Server::http("127.0.0.1:8001").unwrap();
    println!("Rust Punto 2 (SOAP + Trad Nativo) activo en http://127.0.0.1:8001/clisoap2.rs?n=10");

    let client = Client::new();

    for request in server.incoming_requests() {
        let url = request.url();

        if !url.starts_with("/clisoap2.rs") {
            let response = Response::from_string("Error 404").with_status_code(404);
            request.respond(response).unwrap();
            continue;
        }

        let numero = url.split("n=").nth(1).unwrap_or("10").split('&').next().unwrap_or("10");

    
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

        let respuesta_soap = client.post("https://www.dataaccess.com/webservicesserver/NumberConversion.wso")
            .header("Content-Type", "text/xml; charset=utf-8")
            .body(envelope)
            .send();

        let mut resultado_final = String::new();

        match respuesta_soap {
            Ok(res) => {
                let xml_response = res.text().unwrap_or_default();
                if xml_response.contains("<m:NumberToWordsResult>") {
                    let inicio = xml_response.find("<m:NumberToWordsResult>").unwrap() + 23;
                    let fin = xml_response.find("</m:NumberToWordsResult>").unwrap();
                    let texto_ingles = xml_response[inicio..fin].trim().to_string();

                    // --- ETAPA 2: TRADUCCIÓN MEDIANTE API REAL (Apertium) ---
                    let url_trad = format!("https://www.apertium.org/apy/translate?langpair=eng|spa&q={}", texto_ingles);
                    let respuesta_trad = client.get(&url_trad).send();
                    
                    match respuesta_trad {
                        Ok(res_t) => {
                            let json_str = res_t.text().unwrap_or_default();
                            
                            // PARSEO SEGURO CON SERDE_JSON
                            if let Ok(json_parsed) = serde_json::from_str::<Value>(&json_str) {
                                // Navegamos de forma segura por el objeto: responseData -> translatedText
                                if let Some(texto) = json_parsed["responseData"]["translatedText"].as_str() {
                                    resultado_final = texto.trim().to_lowercase();
                                } else {
                                    resultado_final = "Error: Propiedad translatedText no encontrada en el JSON.".to_string();
                                }
                            } else {
                                resultado_final = "Error: La respuesta recibida no es un JSON válido.".to_string();
                            }
                        },
                        Err(_) => resultado_final = "Error conectando al servicio de traducción.".to_string()
                    }
                } else {
                    resultado_final = "Error: El servidor SOAP no devolvió el nodo esperado.".to_string();
                }
            },
            Err(e) => resultado_final = format!("Error de conexión SOAP: {}", e)
        }

        let response = Response::from_string(resultado_final)
            .with_header(tiny_http::Header::from_bytes(&b"Content-Type"[..], &b"text/plain; charset=utf-8"[..]).unwrap());
        request.respond(response).unwrap();
    }
}